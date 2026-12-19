#include "psi/json/JsonParser.h"

#include <cstring>
#include <errno.h>
#include <fstream>
#include <array>
#include <charconv>
#include <stack>
#include <string_view>
#include <vector>

#include "psi/tools/Tools.h"

#include <iostream>
#include <sstream>
#define LOG_INFO_STATIC(x)                                                                                             \
    do {                                                                                                               \
        std::cerr << x << std::endl;                                                                                   \
    } while (0)
#define LOG_ERROR_STATIC(x) LOG_INFO_STATIC(x)

namespace psi::json {

#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wunsafe-buffer-usage"

namespace {

/**
 * @brief Character source over a string with exactly the std::istream behaviour the parser
 * relies on (read of one char, unget, eof), without its cost: istringstream copied the whole
 * input and every one-char read went through a sentry and virtual calls.
 *
 * Mirrors the stream state machine, so the parser behaves the same on any input:
 * - reading past the end sets eof and fail, and leaves the char unchanged;
 * - once failed, reads do nothing (like a failed sentry);
 * - unget clears eof first, then fails if the stream has failed or is at the start.
 */
class StringCursor
{
public:
    explicit StringCursor(std::string_view data)
        : m_data(data)
    {
    }

    StringCursor &read(char *c, std::streamsize)
    {
        if (m_fail) {
            return *this;
        }
        if (m_pos < m_data.size()) {
            *c = m_data[m_pos++];
            return *this;
        }
        m_eof = true;
        m_fail = true;
        return *this;
    }

    StringCursor &unget()
    {
        m_eof = false;
        if (m_fail) {
            return *this;
        }
        if (m_pos > 0) {
            --m_pos;
        } else {
            m_fail = true;
        }
        return *this;
    }

    bool eof() const
    {
        return m_eof;
    }

    /// True once a read went past the end: nothing is read any more.
    bool failed() const
    {
        return m_fail;
    }

    /// What is left to read; nothing once a read has failed (reads do nothing then).
    std::string_view rest() const
    {
        return m_fail ? std::string_view {} : m_data.substr(m_pos);
    }

    /// Moves over n chars of rest(), as n successful reads would.
    void skip(size_t n)
    {
        m_pos += n;
    }

private:
    std::string_view m_data;
    size_t m_pos = 0;
    bool m_eof = false;
    bool m_fail = false;
};

// Classes of a char, looked up in a table: the <cctype> functions are calls that consult the locale,
// and are undefined for the negative values a char above 0x7F has.
enum CharClass : uint8_t {
    SPACE = 1,   // what std::isspace accepts in the "C" locale
    DIGIT = 2,   // 0-9
    FLOAT = 4,   // a char that only a floating point number has
    CLOSING = 8, // } or ]
    PLAIN = 16,  // inside a string: a one-byte char that is stored as it is
};

constexpr std::array<uint8_t, 256> makeCharClasses()
{
    std::array<uint8_t, 256> table {};
    for (const char c : {' ', '\t', '\n', '\v', '\f', '\r'}) {
        table[static_cast<uint8_t>(c)] |= SPACE;
    }
    for (char c = '0'; c <= '9'; ++c) {
        table[static_cast<uint8_t>(c)] |= DIGIT;
    }
    for (const char c : {'.', 'e', 'E', '+', '-'}) {
        table[static_cast<uint8_t>(c)] |= FLOAT;
    }
    table[static_cast<uint8_t>('}')] |= CLOSING;
    table[static_cast<uint8_t>(']')] |= CLOSING;
    for (size_t c = 0; c < 0x80; ++c) {
        if (c != '"' && c != '\\') {
            table[c] |= PLAIN;
        }
    }
    return table;
}

constexpr std::array<uint8_t, 256> CHAR_CLASS = makeCharClasses();

inline bool hasClass(char c, uint8_t classes)
{
    return (CHAR_CLASS[static_cast<uint8_t>(c)] & classes) != 0;
}

/// A number in the plain form -?digits[.digits][(e|E)[+-]digits], which std::from_chars reads to the
/// same value as std::strtod. Anything else (and a value out of range) is left to std::strtod.
bool plainDouble(const char *text, size_t length, double &result)
{
    const char *p = text;
    const char *const end = text + length;
    const auto digits = [&]() {
        const char *const start = p;
        while (p < end && hasClass(*p, DIGIT)) {
            ++p;
        }
        return p > start;
    };
    if (p < end && *p == '-') {
        ++p;
    }
    if (!digits()) {
        return false;
    }
    if (p < end && *p == '.') {
        ++p;
        if (!digits()) {
            return false;
        }
    }
    if (p < end && (*p == 'e' || *p == 'E')) {
        ++p;
        if (p < end && (*p == '+' || *p == '-')) {
            ++p;
        }
        if (!digits()) {
            return false;
        }
    }
    if (p != end) {
        return false;
    }
    const auto r = std::from_chars(text, end, result);
    return r.ec == std::errc() && r.ptr == end;
}

/// Value of a hex digit, -1 for any other char.
int hexValue(char c)
{
    if (c >= '0' && c <= '9') {
        return c - '0';
    }
    if (c >= 'a' && c <= 'f') {
        return c - 'a' + 10;
    }
    if (c >= 'A' && c <= 'F') {
        return c - 'A' + 10;
    }
    return -1;
}

/// Writes the UTF-8 form of a character (1 to 4 bytes) and returns how many bytes it took.
size_t writeUtf8(char *out, uint32_t cp)
{
    if (cp < 0x80) {
        out[0] = static_cast<char>(cp);
        return 1;
    }
    if (cp < 0x800) {
        out[0] = static_cast<char>(0xC0 | (cp >> 6));
        out[1] = static_cast<char>(0x80 | (cp & 0x3F));
        return 2;
    }
    if (cp < 0x10000) {
        out[0] = static_cast<char>(0xE0 | (cp >> 12));
        out[1] = static_cast<char>(0x80 | ((cp >> 6) & 0x3F));
        out[2] = static_cast<char>(0x80 | (cp & 0x3F));
        return 3;
    }
    out[0] = static_cast<char>(0xF0 | (cp >> 18));
    out[1] = static_cast<char>(0x80 | ((cp >> 12) & 0x3F));
    out[2] = static_cast<char>(0x80 | ((cp >> 6) & 0x3F));
    out[3] = static_cast<char>(0x80 | (cp & 0x3F));
    return 4;
}

using ParseStack = std::stack<std::variant<JObject *, JArray *>, std::vector<std::variant<JObject *, JArray *>>>;

std::string readFile(std::ifstream &f)
{
    f.seekg(0, std::ios::end);
    const auto size = f.tellg();
    f.seekg(0, std::ios::beg);
    if (size <= 0) {
        return {};
    }
    std::string content(static_cast<size_t>(size), '\0');
    f.read(content.data(), size);
    content.resize(static_cast<size_t>(f.gcount()));
    return content;
}

} // namespace

const char JsonParser::TRUE_STR[4] = {'t', 'r', 'u', 'e'};
const char JsonParser::FALSE_STR[5] = {'f', 'a', 'l', 's', 'e'};
const char JsonParser::NULL_STR[4] = {'n', 'u', 'l', 'l'};
const char JsonParser::FLOAT_STR[5] = {'.', 'e', 'E', '+', '-'};
const size_t JsonParser::NUMBER_MAX_LEN = 0x20; // 32u;     // 2^5;
const size_t JsonParser::KEY_MAX_LEN = 0x100;   // 256u;    // 2^8;
const size_t JsonParser::STR_MAX_LEN = 0x10000; // 65536u;  // 2^16;

JTree JsonParser::loadFromFile(const std::string &fName)
{
    std::ifstream f(fName, std::ios::binary);
    if (!f.is_open()) {
        LOG_ERROR_STATIC("Could not open fName: " << fName);
        return {};
    }

    std::string content = readFile(f); // one read of the known size, not char by char
    f.close();

    if (content.empty()) {
        LOG_ERROR_STATIC("File is empty, fName: " << fName);
        return {};
    }

    return loadFromString(content);
}

JTree JsonParser::loadFromFile(const std::wstring &fName)
{
    std::ifstream f(tools::wstring_to_utf8(fName), std::ios::binary);
    if (!f.is_open()) {
        LOG_ERROR_STATIC("Could not open fName: " << tools::wstring_to_utf8(fName));
        return {};
    }

    std::string content = readFile(f); // one read of the known size, not char by char
    f.close();

    if (content.empty()) {
        LOG_ERROR_STATIC("File is empty, fName: " << tools::wstring_to_utf8(fName));
        return {};
    }

    return loadFromString(content);
}

JTree JsonParser::loadFromString(const std::string &str)
{
    StringCursor cursor(str);
    return parse(cursor);
}

JTree JsonParser::parse(auto &is)
{
    ParseStack stack; // on a vector: a deque allocates a block for every few entries

    JValue head;
    if (!parseValue(is, JParent {static_cast<JObject *>(nullptr)}, head)) {
        return {};
    }

    bool isValidInput = false;
    std::visit(
        [&](auto &&v) {
            using T = std::decay_t<decltype(v)>;
            if constexpr (std::is_same_v<std::unique_ptr<JObject>, T>) {
                isValidInput = true;
                stack.emplace(v.get());
            } else if constexpr (std::is_same_v<std::unique_ptr<JArray>, T>) {
                isValidInput = true;
                stack.emplace(v.get());
            }
        },
        head);

    if (!isValidInput) {
        return {};
    }

    bool isFailed = false;
    while (!stack.empty()) {
        auto s = stack.top();
        stack.pop();

        std::visit(
            [&](auto &&v) {
                using T = std::decay_t<decltype(v)>;
                if constexpr (std::is_same_v<JObject *, T>) {
                    isFailed = !parseObject(is, *v, stack);
                } else if constexpr (std::is_same_v<JArray *, T>) {
                    isFailed = !parseArray(is, *v, stack);
                }
            },
            s);

        if (isFailed) {
            break;
        }
    }

    if (isFailed) {
        return {};
    }

    return JTree {std::move(head)};
}

bool JsonParser::parseTrue(auto &is, JValue &value)
{
    uint8_t index = 1;
    while (index < 4) {
        char t = 0; // unchanged by a read past the end
        is.read(&t, 1);
        if (t != TRUE_STR[index]) {
            return false;
        }
        ++index;
    }
    value = true;
    return true;
}

bool JsonParser::parseFalse(auto &is, JValue &value)
{
    uint8_t index = 1;
    while (index < 5) {
        char t = 0; // unchanged by a read past the end
        is.read(&t, 1);
        if (t != FALSE_STR[index]) {
            return false;
        }
        ++index;
    }
    value = false;
    return true;
}

bool JsonParser::parseNull(auto &is, JValue &value)
{
    uint8_t index = 1;
    while (index < 4) {
        char t = 0; // unchanged by a read past the end
        is.read(&t, 1);
        if (t != NULL_STR[index]) {
            return false;
        }
        ++index;
    }
    value = JNull();
    return true;
}

bool JsonParser::parseNumber(auto &is, char c, JValue &value)
{
    size_t index = 0;
    char temp[NUMBER_MAX_LEN];
    temp[index++] = c;
    char t = 0; // unchanged by a read past the end
    bool containsFloat = false;

    {
        // The chars of the number that are there are taken at once; the loop below then sees the
        // char after them (or the end of the input) exactly as it would after reading them one by one.
        const std::string_view rest = is.rest();
        size_t run = 0;
        uint8_t seen = 0;
        while (run < rest.size() && (CHAR_CLASS[static_cast<uint8_t>(rest[run])] & (DIGIT | FLOAT))) {
            seen |= CHAR_CLASS[static_cast<uint8_t>(rest[run])];
            ++run;
        }
        if (run > 0) {
            if (index + run >= NUMBER_MAX_LEN) {
                return false;
            }
            std::memcpy(temp + index, rest.data(), run);
            index += run;
            is.skip(run);
            t = rest[run - 1];
            containsFloat = (seen & FLOAT) != 0;
        }
    }

    while (!is.eof()) {
        is.read(&t, 1);
        const uint8_t cls = CHAR_CLASS[static_cast<uint8_t>(t)];
        if (cls & (DIGIT | FLOAT)) {
            containsFloat = containsFloat || (cls & FLOAT) != 0;
            temp[index++] = t;
            if (index >= NUMBER_MAX_LEN) {
                return false;
            }
            continue;
        }
        is.unget();
        break;
    }
    temp[index] = '\0';

    if (containsFloat) {
        double d = 0;
        if (!plainDouble(temp, index, d)) {
            d = std::strtod(temp, nullptr);
            if (errno == ERANGE) {
                errno = 0;
            }
        }
        value = JNumber {d};
        return true;
    }

    // Without a float char the text is digits after the first char, which is a digit or the minus.
    // Up to 18 digits (19 without a sign) cannot overflow, so they are summed up here; longer ones
    // go the old way through strtoll/strtoull with their range handling.
    const bool negative = c == '-';
    const size_t digits = negative ? index - 1 : index;
    if (digits >= 1 && digits <= (negative ? 18u : 19u)) {
        uint64_t sum = 0;
        for (size_t i = negative ? 1 : 0; i < index; ++i) {
            sum = sum * 10 + static_cast<uint64_t>(temp[i] - '0');
        }
        if (negative) {
            const int64_t v = -static_cast<int64_t>(sum);
            if (v >= -32768) {
                value = JNumber {static_cast<int16_t>(v)};
            } else if (v >= -2147483648LL) {
                value = JNumber {static_cast<int32_t>(v)};
            } else {
                value = JNumber {v};
            }
        } else if (sum < 0x10000) {
            value = JNumber {static_cast<uint16_t>(sum)};
        } else if (sum < 0x100000000) {
            value = JNumber {static_cast<uint32_t>(sum)};
        } else {
            value = JNumber {sum};
        }
        return true;
    }

    if (c == '-') {
        errno = 0;
        int64_t v = std::strtoll(temp, nullptr, 10);
        bool rangeErr = (errno == ERANGE);
        errno = 0;
        if (rangeErr) {
            value = JNumber{static_cast<uint16_t>(0)};
        } else if (v >= -32768) {
            value = JNumber{static_cast<int16_t>(v)};
        } else if (v >= -2147483648LL) {
            value = JNumber{static_cast<int32_t>(v)};
        } else {
            value = JNumber{v};
        }
    } else {
        errno = 0;
        uint64_t v = std::strtoull(temp, nullptr, 10);
        bool rangeErr = (errno == ERANGE);
        errno = 0;
        if (v < 0x10000) {
            value = JNumber{static_cast<uint16_t>(v)};
        } else if (v < 0x100000000) {
            value = JNumber{static_cast<uint32_t>(v)};
        } else {
            value = JNumber{v};  // ULLONG_MAX when overflow (ERANGE)
        }
        (void)rangeErr;
    }
    return true;
}

char JsonParser::nextChar(auto &is)
{
    char c = '\0';
    while (!is.eof()) {
        is.read(&c, 1);
        if (hasClass(c, SPACE | CLOSING)) {
            continue;
        }
        break;
    }
    return c;
}

bool JsonParser::nextChildAvailable(auto &is)
{
    char c = 0; // unchanged by a read past the end
    do {
        is.read(&c, 1);
        if (is.failed()) {
            // the input ended: without this a space read last was looked at again and again, forever
            return false;
        }
        if (hasClass(c, SPACE)) {
            continue;
        }
        return c == ',';
    } while (true);
    return false;
}

bool JsonParser::nextParentAvailable(auto &is)
{
    char c = 0; // unchanged by a read past the end
    do {
        is.read(&c, 1);
        if (is.failed()) {
            // the input ended: without this a space read last was looked at again and again, forever
            return false;
        }
        if (hasClass(c, SPACE)) {
            continue;
        }
        return c == '}' || c == ']';
    } while (true);
    return false;
}

int8_t JsonParser::convertUtf8Char(uint8_t c, uint8_t result[2])
{
    result[0] = 0b10000000 | (c & 0b00111111);
    result[1] = 0b11000000 | ((c >> 6) & 0b00011111);
    return 2;
}

template <size_t SZ>
bool JsonParser::parseString(auto &is, char *value, size_t &length)
{
    if (nextChar(is) != '"') {
        return false;
    }

    char c = 0, pC = 0, ppC = 0;
    size_t index = 0;
    bool inEscape = false;
    do {
        if (!inEscape && pC >= 0) {
            // A run of plain one-byte chars is copied at once. Char by char each of them would go
            // through the last branch below: stored, and after it both previous chars are one-byte.
            const std::string_view rest = is.rest();
            size_t run = 0;
            while (run < rest.size() && (CHAR_CLASS[static_cast<uint8_t>(rest[run])] & PLAIN)) {
                ++run;
            }
            if (run > 0) {
                if (index + run >= SZ - 1) {
                    return false;
                }
                std::memcpy(value + index, rest.data(), run);
                index += run;
                is.skip(run);
                ppC = 0;
                pC = rest[run - 1];
                c = pC; // the char read last: a read past the end leaves it as it is
            }
        }
        is.read(&c, 1);
        if (c != '"') {
            if (c < 0) {
                if (pC < 0) {
                    if (ppC >= 0) {
                        value[index++] = pC;
                        if (index >= SZ - 1) {
                            return false;
                        }
                    }
                    value[index++] = c;
                    if (index >= SZ - 1) {
                        return false;
                    }
                }
                inEscape = false;
            } else if (pC < 0 && ppC >= 0) {
                if (index + 3 >= SZ - 1) {
                    return false;
                }
                uint8_t converted[2];
                int8_t len = convertUtf8Char(uint8_t(pC), converted);
                while (len > 0) {
                    value[index++] = static_cast<char>(converted[len - 1]);
                    --len;
                }
                value[index++] = c;
                inEscape = false;
            } else if (inEscape && c == 'u') {
                if (index + 4 >= SZ - 1) {
                    return false;
                }
                uint16_t temp = 0;
                uint8_t t = 0;
                int8_t j = 3;
                while (j >= 0) {
                    is.read(reinterpret_cast<char*>(&t), 1);
                    if (std::isdigit(t)) {
                        temp |= (t - 0x30) << (j * 4);
                    } else if (std::isxdigit(t)) {
                        if (t < 0x61) {
                            temp |= (t - 0x37) << (j * 4);
                        } else {
                            temp |= (t - 0x57) << (j * 4);
                        }
                    }
                    --j;
                }

                // A character above U+FFFF comes as two escapes, a high and a low surrogate: together
                // they are one character. A surrogate without its pair is written as it is.
                uint32_t cp = temp;
                if (cp >= 0xD800 && cp <= 0xDBFF) {
                    const std::string_view rest = is.rest();
                    if (rest.size() >= 6 && rest[0] == '\\' && rest[1] == 'u') {
                        const int h0 = hexValue(rest[2]), h1 = hexValue(rest[3]), h2 = hexValue(rest[4]), h3 = hexValue(rest[5]);
                        if (h0 >= 0 && h1 >= 0 && h2 >= 0 && h3 >= 0) {
                            const uint32_t low = static_cast<uint32_t>((h0 << 12) | (h1 << 8) | (h2 << 4) | h3);
                            if (low >= 0xDC00 && low <= 0xDFFF) {
                                cp = 0x10000 + ((cp - 0xD800) << 10) + (low - 0xDC00);
                                is.skip(6);
                            }
                        }
                    }
                }

                --index; // over the stored backslash; there is room for 4 bytes (checked above)
                index += writeUtf8(value + index, cp);
                inEscape = false;
            } else if (inEscape) {
                // Decode escape sequence: overwrite the stored '\' with the decoded char.
                --index;
                switch (c) {
                case '\\': value[index++] = '\\'; break;
                case '/':  value[index++] = '/';  break;
                case 'b':  value[index++] = '\b'; break;
                case 'f':  value[index++] = '\f'; break;
                case 'n':  value[index++] = '\n'; break;
                case 'r':  value[index++] = '\r'; break;
                case 't':  value[index++] = '\t'; break;
                default:   value[index++] = c;    break;
                }
                if (index >= SZ - 1) {
                    return false;
                }
                inEscape = false;
            } else {
                inEscape = (c == '\\');
                value[index++] = c;
                if (index >= SZ - 1) {
                    return false;
                }
            }
        } else {
            if (inEscape) {
                // \" — escaped double-quote
                --index; // remove stored '\'
                if (index + 2 >= SZ - 1) {
                    return false;
                }
                value[index++] = '"';
                inEscape = false;
            } else {
                if (index >= SZ - 1) {
                    return false;
                }
                value[index] = '\0';
                length = index; // the string may hold a zero char (written as an escape), so its end is not searched for
                return true;
            }
        }
        ppC = pC;
        pC = c;
    } while (!is.eof());

    return false;
}

bool JsonParser::parseValue(auto &is, JParent parent, JValue &value)
{
    auto c = nextChar(is);
    switch (c) {
    case '{':
        value = std::make_unique<JObject>(parent);
        return true;
    case '[':
        value = std::make_unique<JArray>(parent);
        return true;
    case '"': {
        is.unget();
        // One buffer per thread instead of 64 KB of stack for every string value.
        thread_local std::array<char, STR_MAX_LEN> str;
        size_t length = 0;
        if (!parseString<STR_MAX_LEN>(is, str.data(), length)) {
            return false;
        }
        value = JString {std::string(str.data(), length)};
        return true;
    }
    case '-':
        return parseNumber(is, c, value);
    case 't':
        return parseTrue(is, value);
    case 'f':
        return parseFalse(is, value);
    case 'n':
        return parseNull(is, value);
    }

    if (hasClass(c, DIGIT)) {
        return parseNumber(is, c, value);
    }

    return false;
}

JParent JsonParser::getParent(JParent &parent)
{
    std::visit([&](auto &&v) { parent = v->parent(); }, parent);
    return parent;
}

bool JsonParser::parseObject(auto &is, JObject &obj, auto &stack)
{
    // One round reads one member. The next member of the same object is read in the next round at
    // once: going through the stack for it (pushed here, popped by the caller) gives the same order.
    while (true) {
        char key[KEY_MAX_LEN];
        size_t keyLength = 0;
        if (!parseString<KEY_MAX_LEN>(is, key, keyLength)) {
            return false;
        }

        if (nextChar(is) != ':') {
            return false;
        }

        // The value is read straight into its place in the object. When it cannot be read the whole
        // document is dropped, so a member left without a value is never seen.
        // Use the value just inserted: looking it up again by key found the first entry with that key,
        // so with a repeated key the nested object/array was filled into the wrong (earlier) one.
        JValue &stored = obj.insert(JKey(key, keyLength), JValue {});
        if (!parseValue(is, &obj, stored)) {
            return false;
        }

        if (auto *childObj = std::get_if<std::unique_ptr<JObject>>(&stored)) {
            if (!nextParentAvailable(is)) {
                is.unget();
                stack.emplace(childObj->get());
            }
        } else if (auto *childArr = std::get_if<std::unique_ptr<JArray>>(&stored)) {
            if (!nextParentAvailable(is)) {
                is.unget();
                stack.emplace(childArr->get());
            }
        }

        JParent next {static_cast<JObject *>(nullptr)};
        if (!nextSibling(is, &obj, next)) {
            return true;
        }
        if (auto *same = std::get_if<JObject *>(&next); same && *same == &obj) {
            continue;
        }
        stack.push(next);
        return true;
    }
}

bool JsonParser::parseArray(auto &is, JArray &arr, auto &stack)
{
    // See parseObject: one round reads one element, in its place in the array.
    while (true) {
        arr.add(JValue {});
        JValue &stored = arr.m_data.back();
        if (!parseValue(is, &arr, stored)) {
            return false;
        }

        if (auto *childObj = std::get_if<std::unique_ptr<JObject>>(&stored)) {
            if (!nextParentAvailable(is)) {
                is.unget();
                stack.emplace(childObj->get());
            }
        } else if (auto *childArr = std::get_if<std::unique_ptr<JArray>>(&stored)) {
            if (!nextParentAvailable(is)) {
                is.unget();
                stack.emplace(childArr->get());
            }
        }

        JParent next {static_cast<JObject *>(nullptr)};
        if (!nextSibling(is, &arr, next)) {
            return true;
        }
        if (auto *same = std::get_if<JArray *>(&next); same && *same == &arr) {
            continue;
        }
        stack.push(next);
        return true;
    }
}

bool JsonParser::nextSibling(auto &is, JParent parent, JParent &next)
{
    while (true) {
        if (!nextChildAvailable(is)) {
            is.unget();
            if (!nextParentAvailable(is)) {
                is.unget();
            }
            parent = getParent(parent);

            bool needBreak = false;
            std::visit([&](auto &&v) { needBreak = v == nullptr; }, parent);
            if (needBreak) {
                return false;
            }
            continue;
        }

        next = parent;
        return true;
    }
}

#pragma clang diagnostic pop

} // namespace psi::json

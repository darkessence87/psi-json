#include "Writer.h"

#include "psi/json/JArray.h"
#include "psi/json/JObject.h"
#include "psi/tools/Tools.h"

#include <array>
#include <charconv>
#include <cmath>
#include <iomanip>
#include <sstream>
#include <type_traits>

namespace psi::json::detail {

#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wunsafe-buffer-usage"

namespace {

/// For every char: the letter of its two-char escape, or 0 when the char is written as it is.
constexpr std::array<char, 256> makeEscapes()
{
    std::array<char, 256> table {};
    table[static_cast<uint8_t>('"')] = '"';
    table[static_cast<uint8_t>('\\')] = '\\';
    table[static_cast<uint8_t>('\n')] = 'n';
    table[static_cast<uint8_t>('\r')] = 'r';
    table[static_cast<uint8_t>('\t')] = 't';
    table[static_cast<uint8_t>('\b')] = 'b';
    table[static_cast<uint8_t>('\f')] = 'f';
    return table;
}

constexpr std::array<char, 256> ESCAPES = makeEscapes();

template <typename T>
void appendInteger(std::string &out, T v)
{
    char buf[24];
    const auto r = std::to_chars(buf, buf + sizeof(buf), v);
    out.append(buf, static_cast<size_t>(r.ptr - buf));
}

void appendFloating(std::string &out, double v, int precision)
{
    if (std::isfinite(v)) {
        char buf[48];
        const auto r = std::to_chars(buf, buf + sizeof(buf), v, std::chars_format::scientific, precision);
        if (r.ec == std::errc()) {
            out.append(buf, static_cast<size_t>(r.ptr - buf));
            return;
        }
    }
    // inf and nan: as a stream prints them
    std::ostringstream os;
    os << std::scientific << std::setprecision(precision) << v;
    out += os.str();
}

} // namespace

void appendQuoted(std::string &out, std::string_view text)
{
    out += '"';
    size_t start = 0;
    for (size_t i = 0; i < text.size(); ++i) {
        const char escape = ESCAPES[static_cast<uint8_t>(text[i])];
        if (escape) {
            out.append(text.data() + start, i - start); // the chars before it, at once
            out += '\\';
            out += escape;
            start = i + 1;
        }
    }
    out.append(text.data() + start, text.size() - start);
    out += '"';
}

void append(std::string &out, const JNumber &value)
{
    std::visit(
        [&out](auto &&v) {
            using T = std::decay_t<decltype(v)>;
            if constexpr (std::is_same_v<double_t, T>) {
                appendFloating(out, v, 15);
            } else if constexpr (std::is_same_v<float_t, T>) {
                appendFloating(out, static_cast<double>(v), 6);
            } else {
                appendInteger(out, v);
            }
        },
        value);
}

void append(std::string &out, const JString &value)
{
    std::visit(
        [&out](auto &&v) {
            using T = std::decay_t<decltype(v)>;
            if constexpr (std::is_same_v<std::string, T>) {
                appendQuoted(out, v);
            } else if constexpr (std::is_same_v<std::wstring, T>) {
                appendQuoted(out, tools::wstring_to_utf8(v));
            } else {
                static_assert(always_false_v<T>, "not implemented TypeStringValue handler");
            }
        },
        value);
}

void append(std::string &out, const JValue &value)
{
    std::visit(
        [&out](auto &&v) {
            using T = std::decay_t<decltype(v)>;
            if constexpr (std::is_same_v<T, std::unique_ptr<JObject>> || std::is_same_v<T, std::unique_ptr<JArray>>) {
                v->appendTo(out);
            } else if constexpr (std::is_same_v<T, bool>) {
                out += v ? "true" : "false";
            } else if constexpr (std::is_same_v<T, std::nullptr_t>) {
                out += "null";
            } else {
                append(out, v);
            }
        },
        value);
}

#pragma clang diagnostic pop

} // namespace psi::json::detail

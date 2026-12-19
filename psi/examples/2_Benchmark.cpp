// Speed of psi-json: parsing, writing back to text, reading values out of a parsed tree.
// Parts (all when none is named): parse write access
// --doc=TEXT keeps only the documents with TEXT in their name.
// The *.json files of tests/test_data are read from the current directory when they are there.

#include "psi/json/JsonParser.h"

#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <new>
#include <sstream>
#include <string>
#include <vector>

#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wunsafe-buffer-usage"
#pragma clang diagnostic ignored "-Wunsafe-buffer-usage-in-libc-call"
#pragma clang diagnostic ignored "-Wmissing-prototypes"
#pragma clang diagnostic ignored "-Wglobal-constructors"
#pragma clang diagnostic ignored "-Wexit-time-destructors"

// Every allocation of the program is counted.
static size_t g_allocations = 0;

void *operator new(size_t size)
{
    ++g_allocations;
    if (void *p = std::malloc(size ? size : 1)) {
        return p;
    }
    throw std::bad_alloc();
}

void operator delete(void *p) noexcept
{
    std::free(p);
}

void operator delete(void *p, size_t) noexcept
{
    std::free(p);
}

namespace {

using namespace psi::json;
using Clock = std::chrono::steady_clock;

volatile uint64_t g_sink = 0;

/// Runs fn for about 0.3 s (at least 3 times) and prints the time of one run; with bytes, the speed too.
template <typename Fn>
void measure(const char *what, size_t bytes, Fn &&fn)
{
    fn();
    size_t rounds = 1;
    double seconds = 0;
    size_t allocations = 0;
    while (true) {
        const size_t allocBefore = g_allocations;
        const auto start = Clock::now();
        for (size_t i = 0; i < rounds; ++i) {
            fn();
        }
        seconds = std::chrono::duration<double>(Clock::now() - start).count();
        allocations = g_allocations - allocBefore;
        if ((seconds > 0.3 && rounds >= 3) || rounds > (size_t(1) << 30)) {
            break;
        }
        rounds = seconds < 0.01 ? rounds * 8 : rounds * 2 + 1;
    }
    const double one = seconds / double(rounds);
    char time[32];
    if (one >= 1e-3) {
        std::snprintf(time, sizeof(time), "%9.2f ms", one * 1e3);
    } else if (one >= 1e-6) {
        std::snprintf(time, sizeof(time), "%9.2f us", one * 1e6);
    } else {
        std::snprintf(time, sizeof(time), "%9.1f ns", one * 1e9);
    }
    if (bytes) {
        std::printf("%-52s %s %8.1f MB/s %11.1f allocations\n", what, time, double(bytes) / one / 1e6,
                    double(allocations) / double(rounds));
    } else {
        std::printf("%-52s %s %13s %11.2f allocations\n", what, time, "", double(allocations) / double(rounds));
    }
}

bool wanted(int argc, char **argv, const char *part)
{
    if (argc < 2) {
        return true;
    }
    bool named = false;
    for (int i = 1; i < argc; ++i) {
        if (!std::strncmp(argv[i], "--", 2)) {
            continue;
        }
        named = true;
        if (!std::strcmp(argv[i], part)) {
            return true;
        }
    }
    return !named;
}

std::string fileText(const char *name)
{
    std::ifstream f(name, std::ios::binary);
    std::stringstream ss;
    ss << f.rdbuf();
    return ss.str();
}

uint64_t next(uint64_t &state)
{
    state = state * 6364136223846793005ULL + 1442695040888963407ULL;
    return state >> 33;
}

std::string intArray(size_t count)
{
    uint64_t state = 1;
    std::string s = "[";
    for (size_t i = 0; i < count; ++i) {
        s += (i ? "," : "");
        s += std::to_string(next(state) % 100000000);
    }
    return s + "]";
}

std::string doubleArray(size_t count)
{
    uint64_t state = 2;
    std::string s = "[";
    char buf[40];
    for (size_t i = 0; i < count; ++i) {
        std::snprintf(buf, sizeof(buf), "%s%.6f", i ? "," : "", double(next(state) % 100000000) / 1000.0);
        s += buf;
    }
    return s + "]";
}

std::string stringArray(size_t count, size_t length, bool escapes)
{
    uint64_t state = 3;
    std::string s = "[";
    for (size_t i = 0; i < count; ++i) {
        s += (i ? ",\"" : "\"");
        for (size_t k = 0; k < length; ++k) {
            if (escapes && k % 16 == 7) {
                s += "\\n";
            } else {
                s += char('a' + next(state) % 26);
            }
        }
        s += "\"";
    }
    return s + "]";
}

/// Records as a service would send them: an array of objects with 8 fields each.
std::string records(size_t count)
{
    uint64_t state = 4;
    std::string s = "{\"items\":[";
    char buf[320];
    for (size_t i = 0; i < count; ++i) {
        std::snprintf(buf, sizeof(buf),
                      "%s{\"id\":%zu,\"name\":\"user_%zu\",\"email\":\"user_%zu@example.com\",\"active\":%s,"
                      "\"score\":%.3f,\"tags\":[\"a\",\"bb\",\"ccc\"],\"address\":{\"city\":\"City %u\",\"zip\":\"%05u\"},"
                      "\"note\":null}",
                      i ? "," : "", i, i, i, i % 2 ? "true" : "false", double(next(state) % 100000) / 7.0,
                      unsigned(next(state) % 100), unsigned(next(state) % 100000));
        s += buf;
    }
    return s + "],\"total\":" + std::to_string(count) + "}";
}

std::string wideObject(size_t keys)
{
    std::string s = "{";
    for (size_t i = 0; i < keys; ++i) {
        s += (i ? ",\"key_" : "\"key_") + std::to_string(i) + "\":" + std::to_string(i);
    }
    return s + "}";
}

struct Doc {
    std::string name;
    std::string text;
};

std::vector<Doc> documents(const char *filter)
{
    std::vector<Doc> docs;
    for (const char *file : {"test.json", "test4.json", "small-dict.json", "medium-dict.json", "large-dict.json"}) {
        std::string text = fileText(file);
        if (text.empty()) {
            std::printf("(%s is not in the current directory, skipped)\n", file);
            continue;
        }
        docs.push_back({file, std::move(text)});
    }
    docs.push_back({"1000 records of 8 fields", records(1000)});
    docs.push_back({"array of 10000 integers", intArray(10000)});
    docs.push_back({"array of 10000 doubles", doubleArray(10000)});
    docs.push_back({"array of 10000 strings of 12 chars", stringArray(10000, 12, false)});
    docs.push_back({"array of 100 strings of 4000 chars", stringArray(100, 4000, false)});
    docs.push_back({"the same with an escape every 16 chars", stringArray(100, 4000, true)});
    docs.push_back({"object of 1000 keys", wideObject(1000)});
    docs.push_back({"small message of 3 fields", R"({"type":"ping","id":12345,"ok":true})"});
    if (filter) {
        std::erase_if(docs, [&](const Doc &doc) { return doc.name.find(filter) == std::string::npos; });
    }
    return docs;
}

void benchParse(const std::vector<Doc> &docs)
{
    std::printf("\n== loadFromString ==\n");
    for (const auto &doc : docs) {
        measure(doc.name.c_str(), doc.text.size(), [&]() {
            JTree tree = JsonParser::loadFromString(doc.text);
            g_sink += tree.asObject().has_value() + tree.asArray().has_value();
        });
    }
}

void benchWrite(const std::vector<Doc> &docs)
{
    std::printf("\n== toString ==\n");
    for (const auto &doc : docs) {
        JTree tree = JsonParser::loadFromString(doc.text);
        const size_t size = tree.toString().size();
        measure(doc.name.c_str(), size, [&]() { g_sink += tree.toString().size(); });
    }
}

void benchAccess()
{
    std::printf("\n== reading values ==\n");
    const std::string text = R"({"name":"John Smith","long":"a string that does not fit into the small buffer of std::string",)"
                             R"("age":27,"ratio":0.25,"alive":true,"address":{"city":"New York"},)"
                             R"("children":["Catherine","Thomas","Trevor","Anna","Maria","Peter","Paul","Mary","Jane","Luke"],)"
                             R"("numbers":[1,2,3,4,5,6,7,8,9,10],"objects":[{"a":1},{"a":2},{"a":3},{"a":4}],)"
                             R"("k10":0,"k11":0,"k12":0,"k13":0,"k14":0,"k15":0,"k16":0,"k17":0,"k18":0,"k19":0})";
    JTree tree = JsonParser::loadFromString(text);
    const JObject *obj = tree.asObject().value();
    const std::string kName = "name", kLong = "long", kAge = "age", kRatio = "ratio", kAlive = "alive", kAddress = "address",
                      kChildren = "children", kNumbers = "numbers", kObjects = "objects", kMissing = "missing";

    measure("getString, 10 chars", 0, [&]() { g_sink += obj->getString(kName).size(); });
    measure("getString, 65 chars", 0, [&]() { g_sink += obj->getString(kLong).size(); });
    measure("getString with a literal key", 0, [&]() { g_sink += obj->getString("name").size(); });
    measure("getStringW, 10 chars", 0, [&]() { g_sink += obj->getStringW(kName).size(); });
    measure("getNumberInt64", 0, [&]() { g_sink += uint64_t(obj->getNumberInt64(kAge)); });
    measure("getNumberDouble", 0, [&]() { g_sink += uint64_t(obj->getNumberDouble(kRatio) * 4); });
    measure("getBool", 0, [&]() { g_sink += obj->getBool(kAlive); });
    measure("getObject", 0, [&]() { g_sink += obj->getObject(kAddress).has_value(); });
    measure("getArray", 0, [&]() { g_sink += obj->getArray(kChildren).has_value(); });
    measure("a key that is absent", 0, [&]() { g_sink += obj->getString(kMissing).size(); });
    measure("getKeys, 19 keys", 0, [&]() { g_sink += obj->getKeys().size(); });
    measure("getArrayString, 10 strings", 0, [&]() { g_sink += obj->getArrayString(kChildren).size(); });
    measure("getArrayNumberInt64, 10 numbers", 0, [&]() { g_sink += obj->getArrayNumberInt64(kNumbers).size(); });
    measure("getArrayObject, 4 objects", 0, [&]() { g_sink += obj->getArrayObject(kObjects).size(); });

    JTree wide = JsonParser::loadFromString(wideObject(1000));
    const JObject *wideObj = wide.asObject().value();
    const std::string kWide = "key_777";
    measure("getNumberInt64 in an object of 1000 keys", 0, [&]() { g_sink += uint64_t(wideObj->getNumberInt64(kWide)); });

    JTree numbers = JsonParser::loadFromString(intArray(1000));
    const JArray *arr = numbers.asArray().value();
    measure("JArray::data(), 1000 elements", 0, [&]() { g_sink += arr->data().value().size(); });
}

} // namespace

int main(int argc, char **argv)
{
    const bool parse = wanted(argc, argv, "parse");
    const bool write = wanted(argc, argv, "write");
    if (parse || write) {
        const char *filter = nullptr;
        for (int i = 1; i < argc; ++i) {
            if (!std::strncmp(argv[i], "--doc=", 6)) {
                filter = argv[i] + 6;
            }
        }
        const std::vector<Doc> docs = documents(filter);
        if (parse) {
            benchParse(docs);
        }
        if (write) {
            benchWrite(docs);
        }
    }
    if (wanted(argc, argv, "access")) {
        benchAccess();
    }
    std::printf("\n(checksum %llu)\n", static_cast<unsigned long long>(g_sink));
    return 0;
}

#pragma clang diagnostic pop

#include "psi/test/psi_mock.h"
#include "psi/test/TestHelper.h"

#include "psi/json/JsonParser.h"

#include <cstdio>
#include <fstream>
#include <sstream>
#include <stack>
#include <string>
#include <vector>

using namespace psi::json;
using namespace psi::test;

TEST(JsonParserTests, loadFromFile_test1)
{
    auto tree = JsonParser::loadFromFile("test.json");
    auto expectedTree = std::make_unique<JObject>();
    expectedTree->insert("first_name", "John");
    expectedTree->insert("last_name", "Smithærson");
    expectedTree->insert("is_alive", true);
    expectedTree->insert("age", JNumber(27));
    auto address = std::make_unique<JObject>();
    address->insert("street_address", "21 2nd Street");
    address->insert("city", "New York");
    address->insert("state", "NY");
    address->insert("postal_code", "10021-3100");
    expectedTree->insert("address", std::move(address));
    auto phone1 = std::make_unique<JObject>();
    phone1->insert("type", "home");
    phone1->insert("number", "212 555-1234");
    auto phone2 = std::make_unique<JObject>();
    phone2->insert("type", "office");
    phone2->insert("number", "646 555-4567");
    auto phone_numbers = std::make_unique<JArray>();
    phone_numbers->add(std::move(phone1));
    phone_numbers->add(std::move(phone2));
    expectedTree->insert("phone_numbers", std::move(phone_numbers));
    auto children = std::make_unique<JArray>();
    children->add("Catherine");
    children->add("Thomas");
    children->add("Trevor");
    expectedTree->insert("children", std::move(children));
    expectedTree->insert("spouse", JNull());

    EXPECT_EQ(tree.toString(), expectedTree->toString());
}

TEST(JsonParserTests, loadFromFile_test2)
{
    std::ifstream f("test2_expected.json");
    std::string expectedTree;
    f.seekg(0, std::ios::end);
    expectedTree.reserve(f.tellg());
    f.seekg(0, std::ios::beg);
    expectedTree.assign((std::istreambuf_iterator<char>(f)), std::istreambuf_iterator<char>());
    auto tree2 = JsonParser::loadFromFile("test2_expected.json");
    EXPECT_EQ(tree2.toString(), expectedTree);
    auto tree1 = JsonParser::loadFromFile("test2.json");
    EXPECT_EQ(tree1.toString(), expectedTree);
}

TEST(JsonParserTests, loadFromFile_test3)
{
    std::ifstream f("test3_expected.json");
    std::string expectedTree;
    f.seekg(0, std::ios::end);
    expectedTree.reserve(f.tellg());
    f.seekg(0, std::ios::beg);
    expectedTree.assign((std::istreambuf_iterator<char>(f)), std::istreambuf_iterator<char>());
    auto tree2 = JsonParser::loadFromFile("test3_expected.json");
    EXPECT_EQ(tree2.toString(), expectedTree);
    auto tree1 = JsonParser::loadFromFile("test3.json");
    EXPECT_EQ(tree1.toString(), expectedTree);
}

TEST(JsonParserTests, loadFromFile_test4)
{
    std::ifstream f("test4_expected.json");
    std::string expectedTree;
    f.seekg(0, std::ios::end);
    expectedTree.reserve(f.tellg());
    f.seekg(0, std::ios::beg);
    expectedTree.assign((std::istreambuf_iterator<char>(f)), std::istreambuf_iterator<char>());
    auto tree2 = JsonParser::loadFromFile("test4_expected.json");
    EXPECT_EQ(tree2.toString(), expectedTree);
    auto tree1 = JsonParser::loadFromFile("test4.json");
    EXPECT_EQ(tree1.toString(), expectedTree);
}

TEST(JsonParserTests, small_dict)
{
    auto jtree = JsonParser::loadFromFile("small-dict.json");
    size_t objSz = 1;

    std::stack<const JObject *> st;
    st.push(jtree.asObject().value());
    while (!st.empty()) {
        auto obj = st.top();
        st.pop();

        for (const auto &key : obj->getKeys()) {
            if (auto next = obj->getObject(key); next.has_value()) {
                ++objSz;
                st.push(next.value());
            }

            for (const auto &next : obj->getArrayObject(key)) {
                ++objSz;
                st.push(next.value());
            }
        }
    }
    EXPECT_EQ(objSz, 2846u);
}

TEST(JsonParserTests, small_dict_performance)
{
    std::ifstream f("small-dict.json");
    std::string to_parse;
    f.seekg(0, std::ios::end);
    to_parse.reserve(f.tellg());
    f.seekg(0, std::ios::beg);
    to_parse.assign((std::istreambuf_iterator<char>(f)), std::istreambuf_iterator<char>());

    constexpr size_t N = 100;
    JTree result[N];
    size_t k = 0;
    TestHelper::timeFn("small-dict current", [&]() { result[k++] = JsonParser::loadFromString(to_parse); }, N);
}

TEST(JsonParserTests, medium_dict)
{
    auto jtree = JsonParser::loadFromFile("medium-dict.json");
    size_t objSz = 1;

    std::stack<const JObject *> st;
    st.push(jtree.asObject().value());
    while (!st.empty()) {
        auto obj = st.top();
        st.pop();

        for (const auto &key : obj->getKeys()) {
            if (auto next = obj->getObject(key); next.has_value()) {
                ++objSz;
                st.push(next.value());
            }

            for (const auto &next : obj->getArrayObject(key)) {
                ++objSz;
                st.push(next.value());
            }
        }
    }
    EXPECT_EQ(objSz, 32297u);
}

TEST(JsonParserTests, DISABLED_medium_dict_performance)
{
    std::ifstream f("medium-dict.json");
    std::string to_parse;
    f.seekg(0, std::ios::end);
    to_parse.reserve(f.tellg());
    f.seekg(0, std::ios::beg);
    to_parse.assign((std::istreambuf_iterator<char>(f)), std::istreambuf_iterator<char>());

    constexpr size_t N = 10;
    JTree result[N];
    size_t k = 0;
    TestHelper::timeFn("medium-dict current", [&]() { result[k++] = JsonParser::loadFromString(to_parse); }, N);
}

TEST(JsonParserTests, DISABLED_large_dict)
{
    auto jtree = JsonParser::loadFromFile("large-dict.json");
    size_t objSz = 1;

    std::stack<const JObject *> st;
    st.push(jtree.asObject().value());
    while (!st.empty()) {
        auto obj = st.top();
        st.pop();

        for (const auto &key : obj->getKeys()) {
            if (auto next = obj->getObject(key); next.has_value()) {
                ++objSz;
                st.push(next.value());
            }

            for (const auto &next : obj->getArrayObject(key)) {
                ++objSz;
                st.push(next.value());
            }
        }
    }
    EXPECT_EQ(objSz, 154140u);
}

TEST(JsonParserTests, DISABLED_large_dict_performance)
{
    std::ifstream f("large-dict.json");
    std::string to_parse;
    f.seekg(0, std::ios::end);
    to_parse.reserve(f.tellg());
    f.seekg(0, std::ios::beg);
    to_parse.assign((std::istreambuf_iterator<char>(f)), std::istreambuf_iterator<char>());

    constexpr size_t N = 1;
    JTree result[N];
    size_t k = 0;
    TestHelper::timeFn("large-dict current", [&]() { result[k++] = JsonParser::loadFromString(to_parse); }, N);
}

TEST(JsonParserTests, loadFromString)
{
    const std::string src =
        "{\"first_name\":\"F\u00e0r水ka\\u6c34s\\ufFfc\",\"last_name\":\"Smith\",\"is_alive\":true,\"age\":27,"
        "\"address\":{\"street_address\":\"21 2nd Street\",\"city\":\"New "
        "York\",\"state\":\"NY\",\"postal_code\":\"10021-3100\"},\"phone_numbers\":[{\"type\":"
        "\"home\",\"number\":\"212 555-1234\"},{\"type\":\"office\",\"number\":\"646 "
        "555-4567\"}],\"children\":[\"Catherine\",\"Thomas\",\"Trevor\"],\"spouse\":null}";
    JTree head = JsonParser::loadFromString(src);

    const std::string expected = "{\"first_name\":\"Fàr水ka水s￼\",\"last_name\":\"Smith\",\"is_alive\":true,\"age\":27,"
                                 "\"address\":{\"street_address\":\"21 2nd Street\",\"city\":\"New "
                                 "York\",\"state\":\"NY\",\"postal_code\":\"10021-3100\"},\"phone_numbers\":[{\"type\":"
                                 "\"home\",\"number\":\"212 555-1234\"},{\"type\":\"office\",\"number\":\"646 "
                                 "555-4567\"}],\"children\":[\"Catherine\",\"Thomas\",\"Trevor\"],\"spouse\":null}";
    EXPECT_EQ(head.toString(), expected);
}

TEST(JsonParserTests, loadFromFile_wstring_success)
{
    auto tree = JsonParser::loadFromFile(L"test.json");
    EXPECT_TRUE(tree.asObject().has_value());
}

TEST(JsonParserTests, loadFromFile_string_not_found)
{
    auto tree = JsonParser::loadFromFile("no_such_file_xyz.json");
    EXPECT_FALSE(tree.asObject().has_value());
}

TEST(JsonParserTests, loadFromFile_string_empty)
{
    {
        std::ofstream f("_empty_tmp.json");
    }
    auto tree = JsonParser::loadFromFile("_empty_tmp.json");
    EXPECT_FALSE(tree.asObject().has_value());
    std::remove("_empty_tmp.json");
}

TEST(JsonParserTests, loadFromFile_wstring_not_found)
{
    auto tree = JsonParser::loadFromFile(L"no_such_file_xyz.json");
    EXPECT_FALSE(tree.asObject().has_value());
}

TEST(JsonParserTests, loadFromFile_wstring_empty)
{
    {
        std::ofstream f("_empty_tmp2.json");
    }
    auto tree = JsonParser::loadFromFile(L"_empty_tmp2.json");
    EXPECT_FALSE(tree.asObject().has_value());
    std::remove("_empty_tmp2.json");
}

TEST(JsonParserTests, loadFromString_empty_fails)
{
    auto t = JsonParser::loadFromString("");
    EXPECT_FALSE(t.asObject().has_value());
}

TEST(JsonParserTests, loadFromString_non_object_root_fails)
{
    // A bare string is not a valid JSON root (not object/array)
    auto t = JsonParser::loadFromString("\"hello\"");
    EXPECT_FALSE(t.asObject().has_value());
}

TEST(JsonParserTests, loadFromString_null_root_fails)
{
    auto t = JsonParser::loadFromString("null");
    EXPECT_FALSE(t.asObject().has_value());
}

TEST(JsonParserTests, loadFromString_number_root_fails)
{
    auto t = JsonParser::loadFromString("42");
    EXPECT_FALSE(t.asObject().has_value());
}

TEST(JsonParserTests, loadFromString_bool_root_fails)
{
    auto t = JsonParser::loadFromString("true");
    EXPECT_FALSE(t.asObject().has_value());
}

TEST(JsonParserTests, loadFromString_array_root)
{
    auto t = JsonParser::loadFromString("[1,2,3]");
    EXPECT_TRUE(t.asArray().has_value());
    EXPECT_FALSE(t.asObject().has_value());
}

TEST(JsonParserTests, parseNumber_float)
{
    auto t = JsonParser::loadFromString("{\"x\":3.14}");
    EXPECT_TRUE(t.asObject().has_value());
    EXPECT_EQ(t.asObject().value()->getNumberDouble("x"), double_t{3.14});
}

TEST(JsonParserTests, parseNumber_negative_int16)
{
    auto t = JsonParser::loadFromString("{\"x\":-100}");
    EXPECT_TRUE(t.asObject().has_value());
    EXPECT_EQ(t.asObject().value()->getNumberInt16("x"), int32_t{-100});
}

TEST(JsonParserTests, parseNumber_negative_int32)
{
    auto t = JsonParser::loadFromString("{\"x\":-100000}");
    EXPECT_TRUE(t.asObject().has_value());
    EXPECT_EQ(t.asObject().value()->getNumberInt32("x"), int32_t{-100000});
}

TEST(JsonParserTests, parseNumber_negative_int64)
{
    auto t = JsonParser::loadFromString("{\"x\":-10000000000}");
    EXPECT_TRUE(t.asObject().has_value());
    EXPECT_EQ(t.asObject().value()->getNumberInt64("x"), int64_t{-10000000000LL});
}

TEST(JsonParserTests, parseTrue_invalid_fails)
{
    auto t = JsonParser::loadFromString("{\"x\":tXue}");
    EXPECT_FALSE(t.asObject().has_value());
}

TEST(JsonParserTests, parseFalse_invalid_fails)
{
    auto t = JsonParser::loadFromString("{\"x\":fXlse}");
    EXPECT_FALSE(t.asObject().has_value());
}

TEST(JsonParserTests, parseNull_invalid_fails)
{
    auto t = JsonParser::loadFromString("{\"x\":nXll}");
    EXPECT_FALSE(t.asObject().has_value());
}

TEST(JsonParserTests, getString_decodes_escape_sequences)
{
    // RFC 8259 §7: escape sequences MUST be decoded when reading a string value.
    // Bug: getString() currently returns the raw escaped content, not the decoded value.
    auto tree = JsonParser::loadFromString(R"({"key": "foo\"bar\\baz"})");
    auto root = tree.asObject();
    EXPECT_TRUE(root.has_value());
    const std::string result = root.value()->getString("key");
    // Expected: foo"bar\baz  (decoded)
    // Bug produces: foo\"bar\\baz  (raw)
    EXPECT_EQ(result, std::string("foo\"bar\\baz"));
}

TEST(JsonParserTests, getString_decodes_newline_tab)
{
    auto tree = JsonParser::loadFromString(R"({"key": "line1\nline2\ttab"})");
    auto root = tree.asObject();
    EXPECT_TRUE(root.has_value());
    const std::string result = root.value()->getString("key");
    EXPECT_EQ(result, std::string("line1\nline2\ttab"));
}

TEST(JsonParserTests, toString_quotes_string_values)
{
    const std::string input = R"({"key":"hello world","nested":"foo\"bar"})";
    auto tree = JsonParser::loadFromString(input);
    EXPECT_EQ(tree.toString(), input);
}

TEST(JsonParserTests, toString_array_with_strings)
{
    const std::string input = R"({"arr":["a","b","c"]})";
    auto tree = JsonParser::loadFromString(input);
    EXPECT_EQ(tree.toString(), input);
}

TEST(JsonParserTests, toString_array_with_bools)
{
    const std::string input = R"({"arr":[true,false,true]})";
    auto tree = JsonParser::loadFromString(input);
    EXPECT_EQ(tree.toString(), input);
}

// A key may repeat in an object. Each nested value must be parsed into its own entry: the parser
// used to look the just-inserted value up by key, found the first "a", and filled the second
// object's members into the first one.
TEST(JsonParserTests, repeated_key_nested_objects_parsed_into_their_own_entries)
{
    auto tree = JsonParser::loadFromString(R"({"a":{"x":1},"a":{"y":2},"b":[1,2]})");
    auto obj = tree.asObject();
    ASSERT_TRUE(obj.has_value());

    const auto &data = obj.value()->data();
    EXPECT_EQ(data.count("a"), size_t(2));

    auto range = data.equal_range("a");
    std::vector<std::string> nested;
    for (auto itr = range.first; itr != range.second; ++itr) {
        auto child = std::get_if<std::unique_ptr<JObject>>(&itr->second);
        ASSERT_TRUE(child != nullptr);
        nested.push_back((*child)->toString());
    }
    EXPECT_EQ(nested.size(), size_t(2));
    EXPECT_EQ(nested[0], std::string(R"({"x":1})"));
    EXPECT_EQ(nested[1], std::string(R"({"y":2})"));

    EXPECT_EQ(tree.toString(), std::string(R"({"a":{"x":1},"a":{"y":2},"b":[1,2]})"));
}

namespace {
std::string bytesOf(const std::string &s)
{
    static const char *digits = "0123456789ABCDEF";
    std::string result;
    for (unsigned char c : s) {
        result += digits[c >> 4];
        result += digits[c & 15];
        result += ' ';
    }
    return result;
}
} // namespace

// \uXXXX must give the UTF-8 form of that character: one byte below U+0080, two below U+0800.
TEST(JsonParserTests, unicode_escape_gives_utf8)
{
    const std::string u = std::string(1, '\\') + "u"; // the escape itself, written in parts
    auto tree = JsonParser::loadFromString("{\"ascii\":\"" + u + "0041b\",\"latin\":\"" + u + "00e9\",\"cyr\":\"" + u + "0416\",\"euro\":\"" + u
                                           + "20AC\",\"mix\":\"a" + u + "0416b\"}");
    auto obj = tree.asObject();
    ASSERT_TRUE(obj.has_value());
    EXPECT_EQ(bytesOf(obj.value()->getString("ascii")), std::string("41 62 "));
    EXPECT_EQ(bytesOf(obj.value()->getString("latin")), std::string("C3 A9 "));
    EXPECT_EQ(bytesOf(obj.value()->getString("cyr")), std::string("D0 96 "));
    EXPECT_EQ(bytesOf(obj.value()->getString("euro")), std::string("E2 82 AC "));
    EXPECT_EQ(bytesOf(obj.value()->getString("mix")), std::string("61 D0 96 62 "));
}

// A character above U+FFFF comes as two \u escapes (a surrogate pair) and is one 4-byte character.
TEST(JsonParserTests, unicode_escape_surrogate_pair)
{
    const std::string u = std::string(1, '\\') + "u";
    auto tree = JsonParser::loadFromString("{\"smile\":\"" + u + "D83D" + u + "DE00\",\"after\":\"" + u + "D83D" + u + "DE00!\"}");
    auto obj = tree.asObject();
    ASSERT_TRUE(obj.has_value());
    EXPECT_EQ(bytesOf(obj.value()->getString("smile")), std::string("F0 9F 98 80 "));
    EXPECT_EQ(bytesOf(obj.value()->getString("after")), std::string("F0 9F 98 80 21 "));
}

TEST(JsonParserTests, utf8_text_is_kept_as_is)
{
    const std::string input = "{\"k\":\"\xD0\x96\xE2\x82\xAC\xF0\x9F\x98\x80 z\"}";
    auto tree = JsonParser::loadFromString(input);
    ASSERT_TRUE(tree.asObject().has_value());
    EXPECT_EQ(tree.asObject().value()->getString("k"), std::string("\xD0\x96\xE2\x82\xAC\xF0\x9F\x98\x80 z"));
    EXPECT_EQ(tree.toString(), input);
}

// What was read must be written back as valid JSON: a key is escaped like a value.
TEST(JsonParserTests, toString_escapes_keys)
{
    const std::string input = R"({"a\"b\\c":1,"line\nbreak":[true]})";
    auto tree = JsonParser::loadFromString(input);
    ASSERT_TRUE(tree.asObject().has_value());
    EXPECT_EQ(tree.asObject().value()->getKeys().front(), std::string("a\"b\\c"));
    EXPECT_EQ(tree.toString(), input);
}

// A byte above 0x7F outside of a string is an error, not a crash.
TEST(JsonParserTests, non_ascii_outside_of_a_string_fails)
{
    EXPECT_FALSE(JsonParser::loadFromString("{\"a\": \xE9}").asObject().has_value());
    EXPECT_FALSE(JsonParser::loadFromString("{\xD0\x96\"a\": 1}").asObject().has_value());
    EXPECT_FALSE(JsonParser::loadFromString("[\xE9]").asArray().has_value());
    EXPECT_FALSE(JsonParser::loadFromString("[1, \xD0\x96]").asArray().has_value());
}

TEST(JsonParserTests, numbers_round_trip)
{
    const std::string input = R"([0,7,65535,65536,4294967295,4294967296,18446744073709551615,-1,-32768,-32769,-2147483648,-2147483649,-9223372036854775808])";
    auto tree = JsonParser::loadFromString(input);
    ASSERT_TRUE(tree.asArray().has_value());
    EXPECT_EQ(tree.toString(), input);
}

TEST(JsonParserTests, doubles_are_written_with_15_digits)
{
    auto tree = JsonParser::loadFromString("[0.5,-2.25,1e3,915360.1102200537,1.5E-7,0.0,12345678901234567890123456.5]");
    ASSERT_TRUE(tree.asArray().has_value());
    EXPECT_EQ(tree.toString(),
              std::string("[5.000000000000000e-01,-2.250000000000000e+00,1.000000000000000e+03,9.153601102200537e+05,"
                          "1.500000000000000e-07,0.000000000000000e+00,1.234567890123457e+25]"));
}

TEST(JsonParserTests, control_characters_round_trip)
{
    const std::string input = R"({"k":"a\"b\\c\nd\re\tf\bg\fh/i"})";
    auto tree = JsonParser::loadFromString(input);
    ASSERT_TRUE(tree.asObject().has_value());
    EXPECT_EQ(tree.asObject().value()->getString("k"), std::string("a\"b\\c\nd\re\tf\bg\fh/i"));
    EXPECT_EQ(tree.toString(), input);
}

// A document cut after a value and a space must end the parsing: the search for the next ',' or
// closing bracket used to look at that last space forever.
TEST(JsonParserTests, cut_document_ending_with_a_space_does_not_hang)
{
    for (const char *text : {"[1 ", "[1\n", "[true,7e-10\n\t\r", "{\"a\": 1\n", "{\"a\": [1, 2 ", "{\"a\": {\"b\": null\t", "[\"x\" "}) {
        JTree tree = JsonParser::loadFromString(text);
        EXPECT_TRUE(tree.asObject().has_value() || tree.asArray().has_value());
    }
    EXPECT_EQ(JsonParser::loadFromString("[1, 2 ").toString(), std::string("[1,2]"));
    EXPECT_EQ(JsonParser::loadFromString("{\"a\": {\"b\": null\t").toString(), std::string("{\"a\":{\"b\":null}}"));
}

// A zero char written as an escape is a part of the string, not its end.
TEST(JsonParserTests, zero_char_escape_is_kept)
{
    const std::string u = std::string(1, '\\') + "u";
    auto tree = JsonParser::loadFromString("{\"k\":\"a" + u + "0000b\",\"x" + u + "0000y\":1}");
    auto obj = tree.asObject();
    ASSERT_TRUE(obj.has_value());
    EXPECT_EQ(obj.value()->getString("k"), std::string("a\0b", 3));
    EXPECT_EQ(obj.value()->getKeys().back(), std::string("x\0y", 3));
}

// A surrogate without its pair stays what it was: three bytes.
TEST(JsonParserTests, unicode_escape_lone_surrogate)
{
    const std::string u = std::string(1, '\\') + "u";
    auto tree = JsonParser::loadFromString("{\"high\":\"" + u + "D83Dx\",\"low\":\"" + u + "DE00\",\"twice\":\"" + u + "D83D" + u + "D83D" + u
                                           + "DE00\",\"end\":\"" + u + "D83D\"}");
    auto obj = tree.asObject();
    ASSERT_TRUE(obj.has_value());
    EXPECT_EQ(bytesOf(obj.value()->getString("high")), std::string("ED A0 BD 78 "));
    EXPECT_EQ(bytesOf(obj.value()->getString("low")), std::string("ED B8 80 "));
    EXPECT_EQ(bytesOf(obj.value()->getString("twice")), std::string("ED A0 BD F0 9F 98 80 "));
    EXPECT_EQ(bytesOf(obj.value()->getString("end")), std::string("ED A0 BD "));
}

// Text and numbers written through a stream: the same text as toString(), the stream's own
// settings (number format, bool as a word) are not touched.
TEST(JsonParserTests, writeTo_leaves_the_stream_settings)
{
    auto tree = JsonParser::loadFromString(R"({"a":[1,2.5,true,null,"x"],"b":{"c":-7}})");
    ASSERT_TRUE(tree.asObject().has_value());
    std::ostringstream os;
    tree.asObject().value()->writeTo(os);
    EXPECT_EQ(os.str(), tree.toString());
    EXPECT_EQ(os.str(), std::string(R"({"a":[1,2.500000000000000e+00,true,null,"x"],"b":{"c":-7}})"));
    os.str("");
    os << true << ' ' << 0.5;
    EXPECT_EQ(os.str(), std::string("1 0.5"));
}

TEST(JsonParserTests, values_gives_the_elements_without_a_copy)
{
    auto tree = JsonParser::loadFromString(R"({"a":[1,"two",[3]],"e":[]})");
    ASSERT_TRUE(tree.asObject().has_value());
    const auto arr = tree.asObject().value()->getArray("a");
    ASSERT_TRUE(arr.has_value());
    const auto &values = arr.value()->values();
    EXPECT_EQ(values.size(), size_t(3));
    EXPECT_TRUE(std::holds_alternative<JNumber>(values[0]));
    EXPECT_TRUE(std::holds_alternative<JString>(values[1]));
    EXPECT_TRUE(std::holds_alternative<std::unique_ptr<JArray>>(values[2]));
    EXPECT_EQ(&values[0], arr.value()->data().value()[0]);
    EXPECT_TRUE(tree.asObject().value()->getArray("e").value()->values().empty());
}

// Big and small documents with every kind of value come back as they were written.
TEST(JsonParserTests, written_text_parses_to_the_same_text)
{
    std::string text = "{";
    for (int i = 0; i < 300; ++i) {
        text += (i ? ",\"k" : "\"k") + std::to_string(i) + "\":{\"n\":" + std::to_string(i * 7919 - 100000) + ",\"s\":\"v\\n" + std::to_string(i)
                + "\",\"a\":[true,false,null,[],{}," + std::to_string(i) + "]}";
    }
    text += "}";
    auto tree = JsonParser::loadFromString(text);
    ASSERT_TRUE(tree.asObject().has_value());
    EXPECT_EQ(tree.toString(), text);
    EXPECT_EQ(tree.asObject().value()->getKeys().size(), size_t(300));
    EXPECT_EQ(tree.asObject().value()->getObject("k299").value()->getNumberInt64("n"), int64_t(299 * 7919 - 100000));
    EXPECT_EQ(JsonParser::loadFromString(tree.toString()).toString(), text);
}

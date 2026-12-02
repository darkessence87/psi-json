#include "psi/test/psi_mock.h"
#include "psi/test/TestHelper.h"

#include "psi/json/JsonParser.h"

#include <cstdio>
#include <fstream>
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

#include "psi/json/JObject.h"
#include "psi/json/JArray.h"

#include "psi/tools/Tools.h"

#include <sstream>

namespace psi::json {

JObject::JObject(JParent parent)
    : m_parent(parent)
{
}

JValue &JObject::insert(JKey &&key, JValue &&value)
{
    const auto it = m_data.emplace(std::forward<JKey>(key), std::forward<JValue>(value));
    m_data_indices.emplace_back(it);
    return it->second;
}

const JValue *JObject::at(const JKey &key) const
{
    auto it = m_data.find(key);
    return it == m_data.end() ? nullptr : &it->second;
}

std::optional<const JValue *> JObject::get(const JKey &key) const
{
    auto it = m_data.find(key);
    return it == m_data.end() ? std::nullopt : std::make_optional(&it->second);
}

std::vector<JKey> JObject::getKeys() const
{
    std::vector<JKey> result;
    for (auto it : m_data_indices) {
        result.emplace_back(it->first);
    }
    return result;
}

const JObject::DataType &JObject::data() const
{
    return m_data;
}

JParent JObject::parent() const
{
    return m_parent;
}

std::string JObject::toString() const
{
    std::ostringstream os;
    writeTo(os);
    return std::move(os).str();
}

void JObject::writeTo(std::ostream &os) const
{
    os << "{";
    bool first = true;
    for (const auto &it : m_data_indices) {
        if (!first) {
            os << ",";
        }
        first = false;
        os << "\"" << it->first << "\":";
        std::visit(
            [&os](auto &&v) {
                using T = std::decay_t<decltype(v)>;
                if constexpr (std::is_same_v<T, std::unique_ptr<JObject>>) {
                    v->writeTo(os);
                } else if constexpr (std::is_same_v<T, std::unique_ptr<JArray>>) {
                    v->writeTo(os);
                } else if constexpr (std::is_same_v<T, bool>) {
                    os << std::boolalpha << v;
                } else if constexpr (std::is_same_v<T, std::nullptr_t>) {
                    os << "null";
                } else {
                    os << v;
                }
            },
            it->second);
    }
    os << "}";
}

std::ostream &JObject::operator<<(std::ostream &os) const
{
    writeTo(os);
    return os;
}

std::optional<const JArray *> JObject::getArray(const JKey &key) const
{
    auto arr = std::get_if<std::unique_ptr<JArray>>(this->at(key));
    return arr ? std::make_optional(arr->get()) : std::nullopt;
}

std::optional<const JObject *> JObject::getObject(const JKey &key) const
{
    auto optValue = this->at(key);
    if (!optValue) {
        return std::nullopt;
    }

    auto obj = std::get_if<std::unique_ptr<JObject>>(optValue);
    return obj ? std::make_optional(obj->get()) : std::nullopt;
}

std::vector<std::optional<const JObject *>> JObject::getArrayObject(const JKey &key) const
{
    auto optValue = this->at(key);
    if (!optValue) {
        return {};
    }

    auto arr = std::get_if<std::unique_ptr<JArray>>(optValue);
    if (!arr) {
        return {};
    }

    const auto &data = arr->get()->data();
    if (!data.has_value()) {
        return {};
    }

    std::vector<std::optional<const JObject *>> result;
    for (auto v : data.value()) {
        if (auto o = std::get_if<std::unique_ptr<JObject>>(v)) {
            result.emplace_back(o->get());
        } else {
            break;
        }
    }
    return result;
}

int64_t JObject::getNumberInt64(const JKey &key) const
{
    return getNumber<int64_t>(key);
}

int32_t JObject::getNumberInt32(const JKey &key) const
{
    return getNumber<int32_t>(key);
}

int16_t JObject::getNumberInt16(const JKey &key) const
{
    return getNumber<int16_t>(key);
}

uint64_t JObject::getNumberUInt64(const JKey &key) const
{
    return static_cast<uint64_t>(getNumber<int64_t>(key));
}

uint32_t JObject::getNumberUInt32(const JKey &key) const
{
    return static_cast<uint32_t>(getNumber<int32_t>(key));
}

uint16_t JObject::getNumberUInt16(const JKey &key) const
{
    return static_cast<uint16_t>(getNumber<int16_t>(key));
}

double_t JObject::getNumberDouble(const JKey &key) const
{
    return getNumber<double_t>(key);
}

std::string JObject::getString(const JKey &key) const
{
    return getString<std::string>(key);
}

std::wstring JObject::getStringW(const JKey &key) const
{
    return getString<std::wstring>(key);
}

bool JObject::getBool(const JKey &key) const
{
    auto optValue = this->get(key);
    if (!optValue.has_value()) {
        return {};
    }

    if (!std::holds_alternative<bool>(*optValue.value())) {
        return {};
    }

    return std::get<bool>(*optValue.value());
}

std::vector<int64_t> JObject::getArrayNumberInt64(const JKey &key) const
{
    return getArrayOf<int64_t, JNumber>(key);
}

std::vector<std::string> JObject::getArrayString(const JKey &key) const
{
    return getArrayOf<std::string, JString>(key);
}

std::vector<std::wstring> JObject::getArrayStringW(const JKey &key) const
{
    return getArrayOf<std::wstring, JString>(key);
}

template <typename T>
T JObject::getNumber(const JKey &key) const
{
    auto optValue = this->get(key);
    if (!optValue.has_value()) {
        return {};
    }

    if (!std::holds_alternative<JNumber>(*optValue.value())) {
        return {};
    }

    auto v = std::get<JNumber>(*optValue.value());
    T result = getAs<T, JNumber>(v);
    return result;
}

template <typename T>
T JObject::getString(const JKey &key) const
{
    auto optValue = this->get(key);
    if (!optValue.has_value()) {
        return {};
    }

    if (!std::holds_alternative<JString>(*optValue.value())) {
        return {};
    }

    // getAs takes the JValue itself: passing the extracted JString made a temporary JValue copy
    // (and the string was copied once more before that).
    return getAs<T, JString>(*optValue.value());
}

template <typename T, typename V>
std::vector<T> JObject::getArrayOf(const JKey &key) const
{
    auto optValue = this->get(key);
    if (!optValue.has_value()) {
        return {};
    }

    if (!std::holds_alternative<std::unique_ptr<JArray>>(*optValue.value())) {
        return {};
    }

    const auto &arr = std::get<std::unique_ptr<JArray>>(*optValue.value());
    const auto &data = arr->data();
    if (!data.has_value()) {
        return {};
    }

    std::vector<T> result;
    for (const auto &v : data.value()) {
        result.emplace_back(getAs<T, V>(*v));
    }
    return result;
}

template <typename R, typename V>
R JObject::getAs(const JValue &value) const
{
    R result = R();
    std::visit(
        [&result](auto &&v) {
            using TypeValue = std::decay_t<decltype(v)>;
            if constexpr (std::is_same_v<V, TypeValue>) {
                if constexpr (std::is_same_v<V, JNull>) {
                    // not implemented yet
                } else if constexpr (std::is_same_v<V, JNumber>) {
                    std::visit([&result](auto &&vv) { result = static_cast<R>(vv); }, v);
                } else if constexpr (std::is_same_v<V, JString>) {
                    std::visit(
                        [&result](auto &&vv) {
                            using TypeStringValue = std::decay_t<decltype(vv)>;
                            if constexpr (std::is_same_v<R, std::string> && std::is_same_v<std::string, TypeStringValue>) {
                                result = vv;
                            } else if constexpr (std::is_same_v<R, std::wstring>
                                                 && std::is_same_v<std::string, TypeStringValue>) {
                                result = tools::utf8_to_wstring(vv);
                            } else if constexpr (std::is_same_v<std::string, TypeStringValue>) {
                                // @todo: remove std::wstring from JString variant
                            } else if constexpr (std::is_same_v<std::wstring, TypeStringValue>) {
                                // @todo: remove std::wstring from JString variant
                            } else {
                                static_assert(always_false_v<TypeStringValue>, "not implemented TypeStringValue handler");
                            }
                        },
                        v);
                } else if constexpr (std::is_same_v<V, std::unique_ptr<JObject>>) {
                    result = R(v->get());
                } else {
                    static_assert(always_false_v<V>, "not implemented V handler");
                }
            }
        },
        value);
    return result;
}

} // namespace psi::json

#include "psi/json/JArray.h"
#include "psi/json/JObject.h"

#include "Writer.h"

#include <algorithm>
#include <ostream>

namespace psi::json {

JArray::JArray(JParent parent)
    : m_parent(parent)
{
}

void JArray::add(JValue &&value)
{
    if (m_data.size() == m_data.capacity()) {
        // room for 4 at once, then twice as much (see JObject::insert)
        m_data.reserve(std::max<size_t>(4, m_data.capacity() * 2));
    }
    m_data.emplace_back(std::forward<JValue>(value));
}

std::optional<std::vector<const JValue *>> JArray::data() const
{
    std::vector<const JValue *> result;
    result.reserve(m_data.size());
    for (const auto &v : m_data) {
        result.emplace_back(&v);
    }
    return m_data.empty() ? std::nullopt : std::make_optional(std::move(result));
}

const JArray::DataType &JArray::values() const
{
    return m_data;
}

JParent JArray::parent() const
{
    return m_parent;
}

std::ostream &JArray::operator<<(std::ostream &os) const
{
    writeTo(os);
    return os;
}

std::string JArray::toString() const
{
    std::string out;
    appendTo(out);
    return out;
}

void JArray::appendTo(std::string &out) const
{
    out += '[';
    bool first = true;
    for (const auto &value : m_data) {
        if (!first) {
            out += ',';
        }
        first = false;
        detail::append(out, value);
    }
    out += ']';
}

void JArray::writeTo(std::ostream &os) const
{
    os << toString();
}

} // namespace psi::json

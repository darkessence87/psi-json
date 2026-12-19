
#include "psi/json/JTypes.h"

#include "Writer.h"

#include <ostream>

namespace psi::json {

std::ostream &operator<<(std::ostream &os, const JNull &)
{
    os << "null";
    return os;
}

std::ostream &operator<<(std::ostream &os, const JNumber &value)
{
    std::string text;
    detail::append(text, value);
    os << text;
    return os;
}

std::ostream &operator<<(std::ostream &os, const JString &value)
{
    std::string text;
    detail::append(text, value);
    os << text;
    return os;
}

} // namespace psi::json

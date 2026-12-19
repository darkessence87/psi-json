#pragma once

#include "psi/json/JTypes.h"

#include <string>
#include <string_view>

namespace psi::json::detail {

/**
 * @brief Appends @p text in quotes, with the chars JSON does not allow as they are written as escapes.
 */
void appendQuoted(std::string &out, std::string_view text);

/**
 * @brief Appends the text of a number: integers as they are, floating point ones in the
 * scientific form with 15 digits after the point (6 for float).
 */
void append(std::string &out, const JNumber &value);

/**
 * @brief Appends a string value in quotes (see appendQuoted).
 */
void append(std::string &out, const JString &value);

/**
 * @brief Appends any value; objects and arrays with everything they hold.
 */
void append(std::string &out, const JValue &value);

} // namespace psi::json::detail

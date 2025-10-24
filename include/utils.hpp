#ifndef UTILS_HPP
#define UTILS_HPP

#include <string>
#include <string_view>
#include <algorithm>
#include <cctype>

namespace clipboard_historian {
namespace utils {

/**
 * @brief Trim whitespace from both ends of a string
 * @param str The string to trim
 * @return Trimmed string
 */
[[nodiscard]] inline std::string trim(std::string_view str) {
    const auto start = std::find_if_not(str.begin(), str.end(), 
        [](unsigned char ch) { return std::isspace(ch); });
    const auto end = std::find_if_not(str.rbegin(), str.rend(),
        [](unsigned char ch) { return std::isspace(ch); }).base();
    
    return (start < end) ? std::string(start, end) : std::string{};
}

/**
 * @brief Convert a string to lowercase
 * @param str The string to convert
 * @return Lowercase string
 */
[[nodiscard]] inline std::string toLower(std::string_view str) {
    std::string result;
    result.reserve(str.size());
    std::transform(str.begin(), str.end(), std::back_inserter(result),
        [](unsigned char ch) { return static_cast<char>(std::tolower(ch)); });
    return result;
}

/**
 * @brief Check if a string contains another string (case-insensitive)
 * @param haystack The string to search in
 * @param needle The string to search for
 * @return true if needle is found in haystack
 */
[[nodiscard]] inline bool containsIgnoreCase(
    std::string_view haystack,
    std::string_view needle
) {
    if (needle.empty()) {
        return true;
    }
    if (haystack.size() < needle.size()) {
        return false;
    }
    
    const std::string lowerHaystack = toLower(haystack);
    const std::string lowerNeedle = toLower(needle);
    
    return lowerHaystack.find(lowerNeedle) != std::string::npos;
}

/**
 * @brief Escape special characters for display
 * @param str The string to escape
 * @return Escaped string
 */
[[nodiscard]] inline std::string escapeForDisplay(std::string_view str) {
    std::string result;
    result.reserve(str.size() + str.size() / 4);
    
    for (const char ch : str) {
        switch (ch) {
            case '\n': result += "\\n"; break;
            case '\r': result += "\\r"; break;
            case '\t': result += "\\t"; break;
            case '\\': result += "\\\\"; break;
            default:   result += ch; break;
        }
    }
    
    return result;
}

/**
 * @brief Truncate a string to a maximum length
 * @param str The string to truncate
 * @param maxLength Maximum length
 * @param suffix Suffix to append if truncated (default: "...")
 * @return Truncated string
 */
[[nodiscard]] inline std::string truncate(
    std::string_view str,
    std::size_t maxLength,
    std::string_view suffix = "..."
) {
    if (str.size() <= maxLength) {
        return std::string(str);
    }
    
    const std::size_t truncatedLength = (maxLength > suffix.size()) 
        ? maxLength - suffix.size() 
        : 0;
    
    return std::string(str.substr(0, truncatedLength)) + std::string(suffix);
}

/**
 * @brief Check if a string is empty or contains only whitespace
 * @param str The string to check
 * @return true if string is blank
 */
[[nodiscard]] inline bool isBlank(std::string_view str) noexcept {
    return std::all_of(str.begin(), str.end(),
        [](unsigned char ch) { return std::isspace(ch); });
}

} // namespace utils
} // namespace clipboard_historian

#endif // UTILS_HPP

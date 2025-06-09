#ifndef UTILS_HPP
#define UTILS_HPP

#include <string>
#include <chrono>
#include <iomanip>
#include <sstream>

namespace clipboard_historian {
namespace utils {

/**
 * @brief Get current timestamp as formatted string
 * @param format strftime format string (default: "%Y-%m-%d %H:%M:%S")
 * @return Formatted timestamp string
 */
inline std::string getCurrentTimestamp(const std::string& format = "%Y-%m-%d %H:%M:%S") {
    auto now = std::chrono::system_clock::now();
    auto time_t_now = std::chrono::system_clock::to_time_t(now);
    std::tm tm_now{};
    
#ifdef _WIN32
    localtime_s(&tm_now, &time_t_now);
#else
    localtime_r(&time_t_now, &tm_now);
#endif
    
    std::ostringstream oss;
    oss << std::put_time(&tm_now, format.c_str());
    return oss.str();
}

/**
 * @brief Get timestamp in ISO 8601 format for database storage
 * @return ISO 8601 formatted timestamp
 */
inline std::string getISOTimestamp() {
    return getCurrentTimestamp("%Y-%m-%dT%H:%M:%S");
}

/**
 * @brief Escape special characters for safe database storage
 * @param input Raw string input
 * @return Escaped string safe for storage
 */
inline std::string escapeForStorage(const std::string& input) {
    std::string result;
    result.reserve(input.size() * 1.1);
    
    for (char c : input) {
        switch (c) {
            case '\n': result += "\\n"; break;
            case '\r': result += "\\r"; break;
            case '\t': result += "\\t"; break;
            case '\\': result += "\\\\"; break;
            default: result += c; break;
        }
    }
    return result;
}

/**
 * @brief Unescape characters from database storage format
 * @param input Escaped string from storage
 * @return Original unescaped string
 */
inline std::string unescapeFromStorage(const std::string& input) {
    std::string result;
    result.reserve(input.size());
    
    for (size_t i = 0; i < input.size(); ++i) {
        if (input[i] == '\\' && i + 1 < input.size()) {
            switch (input[i + 1]) {
                case 'n': result += '\n'; ++i; break;
                case 'r': result += '\r'; ++i; break;
                case 't': result += '\t'; ++i; break;
                case '\\': result += '\\'; ++i; break;
                default: result += input[i]; break;
            }
        } else {
            result += input[i];
        }
    }
    return result;
}

/**
 * @brief Trim whitespace from both ends of a string
 * @param str Input string
 * @return Trimmed string
 */
inline std::string trim(const std::string& str) {
    const auto start = str.find_first_not_of(" \t\n\r");
    if (start == std::string::npos) return "";
    const auto end = str.find_last_not_of(" \t\n\r");
    return str.substr(start, end - start + 1);
}

} // namespace utils
} // namespace clipboard_historian

#endif // UTILS_HPP
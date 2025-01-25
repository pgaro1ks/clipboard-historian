#include "history_database.hpp"

#include <fstream>
#include <sstream>
#include <algorithm>
#include <cstdlib>
#include <iomanip>
#include <regex>

namespace clipboard_historian {

std::string HistoryEntry::format_timestamp() const {
    char buffer[64];
    std::strftime(buffer, sizeof(buffer), "%Y-%m-%d %H:%M:%S", 
                  std::localtime(&timestamp));
    return std::string(buffer);
}

HistoryDatabase::HistoryDatabase(const std::string& db_path)
    : db_path_(db_path.empty() ? get_default_db_path() : db_path) {}

std::string HistoryDatabase::get_default_db_path() const {
    const char* home = std::getenv("HOME");
    if (home) {
        return std::string(home) + "/.clipboard_history.db";
    }
    return ".clipboard_history.db";
}

std::string HistoryDatabase::escape_content(const std::string& content) const {
    std::string escaped;
    escaped.reserve(content.size());
    
    for (char c : content) {
        switch (c) {
            case '\n': escaped += "\\n"; break;
            case '\r': escaped += "\\r"; break;
            case '\t': escaped += "\\t"; break;
            case '\\': escaped += "\\\\"; break;
            default: escaped += c;
        }
    }
    return escaped;
}

std::string HistoryDatabase::unescape_content(const std::string& content) const {
    std::string unescaped;
    unescaped.reserve(content.size());
    
    for (size_t i = 0; i < content.size(); ++i) {
        if (content[i] == '\\' && i + 1 < content.size()) {
            switch (content[i + 1]) {
                case 'n': unescaped += '\n'; ++i; break;
                case 'r': unescaped += '\r'; ++i; break;
                case 't': unescaped += '\t'; ++i; break;
                case '\\': unescaped += '\\'; ++i; break;
                default: unescaped += content[i];
            }
        } else {
            unescaped += content[i];
        }
    }
    return unescaped;
}

int HistoryDatabase::add_entry(const std::string& content) {
    auto entries = load_all();
    
    // Skip if identical to the most recent entry
    if (!entries.empty() && entries.back().content == content) {
        return entries.back().id;
    }

    HistoryEntry entry;
    entry.id = entries.empty() ? 1 : entries.back().id + 1;
    entry.timestamp = std::time(nullptr);
    entry.content = content;

    save_entry(entry);
    return entry.id;
}

void HistoryDatabase::save_entry(const HistoryEntry& entry) {
    std::ofstream file(db_path_, std::ios::app);
    if (file) {
        file << entry.id << "|" 
             << entry.timestamp << "|" 
             << escape_content(entry.content) << "\n";
    }
}

std::vector<HistoryEntry> HistoryDatabase::load_all() const {
    std::vector<HistoryEntry> entries;
    std::ifstream file(db_path_);
    
    if (!file) {
        return entries;
    }

    std::string line;
    while (std::getline(file, line)) {
        if (line.empty()) continue;

        // Parse: id|timestamp|content
        size_t first_sep = line.find('|');
        size_t second_sep = line.find('|', first_sep + 1);
        
        if (first_sep == std::string::npos || 
            second_sep == std::string::npos) {
            continue;
        }

        HistoryEntry entry;
        entry.id = std::stoi(line.substr(0, first_sep));
        entry.timestamp = std::stol(line.substr(first_sep + 1, 
                                                second_sep - first_sep - 1));
        entry.content = unescape_content(line.substr(second_sep + 1));
        
        entries.push_back(entry);
    }

    return entries;
}

std::vector<HistoryEntry> HistoryDatabase::search(const std::string& query) const {
    auto all_entries = load_all();
    std::vector<HistoryEntry> results;

    std::string lower_query = query;
    std::transform(lower_query.begin(), lower_query.end(), 
                   lower_query.begin(), ::tolower);

    for (const auto& entry : all_entries) {
        std::string lower_content = entry.content;
        std::transform(lower_content.begin(), lower_content.end(),
                       lower_content.begin(), ::tolower);
        
        if (lower_content.find(lower_query) != std::string::npos) {
            results.push_back(entry);
        }
    }

    return results;
}

std::vector<HistoryEntry> HistoryDatabase::get_recent(int count) const {
    auto all_entries = load_all();
    
    if (static_cast<int>(all_entries.size()) <= count) {
        return all_entries;
    }

    return std::vector<HistoryEntry>(
        all_entries.end() - count,
        all_entries.end()
    );
}

std::optional<HistoryEntry> HistoryDatabase::get_by_id(int id) const {
    auto all_entries = load_all();
    
    for (const auto& entry : all_entries) {
        if (entry.id == id) {
            return entry;
        }
    }

    return std::nullopt;
}

void HistoryDatabase::clear() {
    std::ofstream file(db_path_, std::ios::trunc);
    // File is cleared by opening in trunc mode
}

int HistoryDatabase::count() const {
    return static_cast<int>(load_all().size());
}

} // namespace clipboard_historian

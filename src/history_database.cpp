#include "history_database.hpp"
#include "utils.hpp"
#include <fstream>
#include <sstream>
#include <algorithm>
#include <iostream>

namespace clipboard_historian {

class HistoryDatabase::Impl {
public:
    std::string db_path;
    std::vector<ClipboardEntry> entries;
    size_t max_entries = 10000;
    bool loaded = false;
    mutable std::mutex db_mutex;
    
    void ensureLoaded() {
        if (!loaded) {
            loadFromDisk();
            loaded = true;
        }
    }
    
    void loadFromDisk() {
        entries.clear();
        std::ifstream file(db_path);
        if (!file.is_open()) {
            return;
        }
        
        std::string line;
        while (std::getline(file, line)) {
            if (line.empty()) continue;
            
            auto sep_pos = line.find('|');
            if (sep_pos == std::string::npos) continue;
            
            ClipboardEntry entry;
            entry.timestamp = line.substr(0, sep_pos);
            entry.content = utils::unescapeFromStorage(line.substr(sep_pos + 1));
            entries.push_back(std::move(entry));
        }
    }
    
    void saveToDisk() {
        std::ofstream file(db_path, std::ios::trunc);
        if (!file.is_open()) {
            std::cerr << "Error: Could not open database file for writing: " << db_path << std::endl;
            return;
        }
        
        for (const auto& entry : entries) {
            file << entry.timestamp << "|" << utils::escapeForStorage(entry.content) << "\n";
        }
    }
    
    void enforceMaxEntries() {
        if (entries.size() > max_entries) {
            entries.erase(entries.begin(), entries.begin() + (entries.size() - max_entries));
        }
    }
};

HistoryDatabase::HistoryDatabase(const std::string& path)
    : pImpl(std::make_unique<Impl>()) {
    pImpl->db_path = path;
}

HistoryDatabase::~HistoryDatabase() {
    std::lock_guard<std::mutex> lock(pImpl->db_mutex);
    if (pImpl->loaded) {
        pImpl->saveToDisk();
    }
}

void HistoryDatabase::addEntry(const std::string& content) {
    if (utils::trim(content).empty()) {
        return;
    }
    
    std::lock_guard<std::mutex> lock(pImpl->db_mutex);
    pImpl->ensureLoaded();
    
    // Avoid duplicate consecutive entries
    if (!pImpl->entries.empty() && pImpl->entries.back().content == content) {
        return;
    }
    
    ClipboardEntry entry;
    entry.timestamp = utils::getISOTimestamp();
    entry.content = content;
    
    pImpl->entries.push_back(std::move(entry));
    pImpl->enforceMaxEntries();
    pImpl->saveToDisk();
}

std::vector<ClipboardEntry> HistoryDatabase::search(const std::string& query, size_t limit) const {
    std::lock_guard<std::mutex> lock(pImpl->db_mutex);
    pImpl->ensureLoaded();
    
    std::vector<ClipboardEntry> results;
    std::string lower_query = query;
    std::transform(lower_query.begin(), lower_query.end(), lower_query.begin(), ::tolower);
    
    // Search from newest to oldest
    for (auto it = pImpl->entries.rbegin(); it != pImpl->entries.rend() && results.size() < limit; ++it) {
        std::string lower_content = it->content;
        std::transform(lower_content.begin(), lower_content.end(), lower_content.begin(), ::tolower);
        
        if (lower_content.find(lower_query) != std::string::npos) {
            results.push_back(*it);
        }
    }
    
    return results;
}

std::vector<ClipboardEntry> HistoryDatabase::getRecent(size_t count) const {
    std::lock_guard<std::mutex> lock(pImpl->db_mutex);
    pImpl->ensureLoaded();
    
    std::vector<ClipboardEntry> results;
    size_t start = pImpl->entries.size() > count ? pImpl->entries.size() - count : 0;
    
    for (size_t i = pImpl->entries.size(); i > start; --i) {
        results.push_back(pImpl->entries[i - 1]);
    }
    
    return results;
}

size_t HistoryDatabase::size() const {
    std::lock_guard<std::mutex> lock(pImpl->db_mutex);
    pImpl->ensureLoaded();
    return pImpl->entries.size();
}

void HistoryDatabase::clear() {
    std::lock_guard<std::mutex> lock(pImpl->db_mutex);
    pImpl->entries.clear();
    pImpl->loaded = true;
    pImpl->saveToDisk();
}

void HistoryDatabase::setMaxEntries(size_t max) {
    std::lock_guard<std::mutex> lock(pImpl->db_mutex);
    pImpl->max_entries = max;
    pImpl->enforceMaxEntries();
}

} // namespace clipboard_historian
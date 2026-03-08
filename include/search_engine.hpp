#ifndef SEARCH_ENGINE_HPP
#define SEARCH_ENGINE_HPP

#include <string>
#include <vector>
#include <regex>
#include <functional>
#include "history_database.hpp"

namespace clipboard_historian {

enum class SearchMode {
    EXACT,
    CONTAINS,
    REGEX,
    FUZZY
};

struct SearchOptions {
    SearchMode mode = SearchMode::CONTAINS;
    bool case_sensitive = false;
    size_t max_results = 100;
    std::string date_from;
    std::string date_to;
};

struct SearchResult {
    ClipboardEntry entry;
    double relevance_score;
    std::vector<std::pair<size_t, size_t>> match_positions;
};

class SearchEngine {
public:
    explicit SearchEngine(HistoryDatabase& database);
    ~SearchEngine() = default;
    
    // Non-copyable
    SearchEngine(const SearchEngine&) = delete;
    SearchEngine& operator=(const SearchEngine&) = delete;
    
    // Search methods
    std::vector<SearchResult> search(const std::string& query, 
                                      const SearchOptions& options = SearchOptions());
    
    std::vector<SearchResult> searchExact(const std::string& query, bool case_sensitive = false);
    std::vector<SearchResult> searchContains(const std::string& query, bool case_sensitive = false);
    std::vector<SearchResult> searchRegex(const std::string& pattern);
    std::vector<SearchResult> searchFuzzy(const std::string& query, double threshold = 0.6);
    
    // Filter results by date range
    std::vector<SearchResult> filterByDateRange(const std::vector<SearchResult>& results,
                                                 const std::string& from,
                                                 const std::string& to);
    
    // Sort results
    void sortByRelevance(std::vector<SearchResult>& results);
    void sortByDate(std::vector<SearchResult>& results, bool descending = true);
    
private:
    HistoryDatabase& database_;
    
    double calculateFuzzyScore(const std::string& text, const std::string& query);
    std::string toLower(const std::string& str);
    std::vector<std::pair<size_t, size_t>> findMatchPositions(const std::string& text,
                                                               const std::string& query,
                                                               bool case_sensitive);
    int levenshteinDistance(const std::string& s1, const std::string& s2);
};

} // namespace clipboard_historian

#endif // SEARCH_ENGINE_HPP
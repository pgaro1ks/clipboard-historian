#include "search_engine.hpp"
#include <algorithm>
#include <cctype>
#include <cmath>

namespace clipboard_historian {

SearchEngine::SearchEngine(HistoryDatabase& database)
    : database_(database) {}

std::vector<SearchResult> SearchEngine::search(const std::string& query,
                                                const SearchOptions& options) {
    std::vector<SearchResult> results;
    
    switch (options.mode) {
        case SearchMode::EXACT:
            results = searchExact(query, options.case_sensitive);
            break;
        case SearchMode::CONTAINS:
            results = searchContains(query, options.case_sensitive);
            break;
        case SearchMode::REGEX:
            results = searchRegex(query);
            break;
        case SearchMode::FUZZY:
            results = searchFuzzy(query);
            break;
    }
    
    // Apply date filter if specified
    if (!options.date_from.empty() || !options.date_to.empty()) {
        results = filterByDateRange(results, options.date_from, options.date_to);
    }
    
    // Sort by relevance
    sortByRelevance(results);
    
    // Limit results
    if (results.size() > options.max_results) {
        results.resize(options.max_results);
    }
    
    return results;
}

std::vector<SearchResult> SearchEngine::searchExact(const std::string& query, 
                                                     bool case_sensitive) {
    std::vector<SearchResult> results;
    auto entries = database_.search(query);
    
    std::string search_query = case_sensitive ? query : toLower(query);
    
    for (const auto& entry : entries) {
        std::string content = case_sensitive ? entry.content : toLower(entry.content);
        
        if (content == search_query) {
            SearchResult result;
            result.entry = entry;
            result.relevance_score = 1.0;
            result.match_positions = {{0, entry.content.length()}};
            results.push_back(result);
        }
    }
    
    return results;
}

std::vector<SearchResult> SearchEngine::searchContains(const std::string& query,
                                                        bool case_sensitive) {
    std::vector<SearchResult> results;
    auto entries = database_.search(query);
    
    for (const auto& entry : entries) {
        auto positions = findMatchPositions(entry.content, query, case_sensitive);
        
        if (!positions.empty()) {
            SearchResult result;
            result.entry = entry;
            // Score based on match density
            result.relevance_score = static_cast<double>(positions.size() * query.length()) 
                                   / entry.content.length();
            result.match_positions = positions;
            results.push_back(result);
        }
    }
    
    return results;
}

std::vector<SearchResult> SearchEngine::searchRegex(const std::string& pattern) {
    std::vector<SearchResult> results;
    
    try {
        std::regex re(pattern, std::regex::ECMAScript | std::regex::icase);
        auto entries = database_.getRecent(1000); // Search through recent entries
        
        for (const auto& entry : entries) {
            std::smatch match;
            std::string::const_iterator searchStart(entry.content.cbegin());
            std::vector<std::pair<size_t, size_t>> positions;
            
            while (std::regex_search(searchStart, entry.content.cend(), match, re)) {
                size_t pos = match.position() + (searchStart - entry.content.cbegin());
                positions.push_back({pos, match.length()});
                searchStart = match.suffix().first;
            }
            
            if (!positions.empty()) {
                SearchResult result;
                result.entry = entry;
                result.relevance_score = static_cast<double>(positions.size()) / entry.content.length();
                result.match_positions = positions;
                results.push_back(result);
            }
        }
    } catch (const std::regex_error&) {
        // Invalid regex, return empty results
    }
    
    return results;
}

std::vector<SearchResult> SearchEngine::searchFuzzy(const std::string& query,
                                                     double threshold) {
    std::vector<SearchResult> results;
    auto entries = database_.getRecent(500);
    
    for (const auto& entry : entries) {
        double score = calculateFuzzyScore(entry.content, query);
        
        if (score >= threshold) {
            SearchResult result;
            result.entry = entry;
            result.relevance_score = score;
            results.push_back(result);
        }
    }
    
    return results;
}

std::vector<SearchResult> SearchEngine::filterByDateRange(
    const std::vector<SearchResult>& results,
    const std::string& from,
    const std::string& to) {
    
    std::vector<SearchResult> filtered;
    
    for (const auto& result : results) {
        bool include = true;
        
        if (!from.empty() && result.entry.timestamp < from) {
            include = false;
        }
        if (!to.empty() && result.entry.timestamp > to) {
            include = false;
        }
        
        if (include) {
            filtered.push_back(result);
        }
    }
    
    return filtered;
}

void SearchEngine::sortByRelevance(std::vector<SearchResult>& results) {
    std::sort(results.begin(), results.end(),
              [](const SearchResult& a, const SearchResult& b) {
                  return a.relevance_score > b.relevance_score;
              });
}

void SearchEngine::sortByDate(std::vector<SearchResult>& results, bool descending) {
    std::sort(results.begin(), results.end(),
              [descending](const SearchResult& a, const SearchResult& b) {
                  if (descending) {
                      return a.entry.timestamp > b.entry.timestamp;
                  }
                  return a.entry.timestamp < b.entry.timestamp;
              });
}

double SearchEngine::calculateFuzzyScore(const std::string& text, 
                                          const std::string& query) {
    std::string lower_text = toLower(text);
    std::string lower_query = toLower(query);
    
    // Use Levenshtein distance for fuzzy matching
    // Check substrings of similar length to query
    double best_score = 0.0;
    size_t window_size = query.length();
    
    if (text.length() < window_size) {
        int dist = levenshteinDistance(lower_text, lower_query);
        return 1.0 - static_cast<double>(dist) / std::max(text.length(), query.length());
    }
    
    for (size_t i = 0; i <= text.length() - window_size; ++i) {
        std::string substring = lower_text.substr(i, window_size);
        int dist = levenshteinDistance(substring, lower_query);
        double score = 1.0 - static_cast<double>(dist) / window_size;
        best_score = std::max(best_score, score);
    }
    
    return best_score;
}

std::string SearchEngine::toLower(const std::string& str) {
    std::string result = str;
    std::transform(result.begin(), result.end(), result.begin(),
                   [](unsigned char c) { return std::tolower(c); });
    return result;
}

std::vector<std::pair<size_t, size_t>> SearchEngine::findMatchPositions(
    const std::string& text,
    const std::string& query,
    bool case_sensitive) {
    
    std::vector<std::pair<size_t, size_t>> positions;
    
    std::string search_text = case_sensitive ? text : toLower(text);
    std::string search_query = case_sensitive ? query : toLower(query);
    
    size_t pos = 0;
    while ((pos = search_text.find(search_query, pos)) != std::string::npos) {
        positions.push_back({pos, query.length()});
        pos += query.length();
    }
    
    return positions;
}

int SearchEngine::levenshteinDistance(const std::string& s1, const std::string& s2) {
    const size_t m = s1.length();
    const size_t n = s2.length();
    
    std::vector<std::vector<int>> dp(m + 1, std::vector<int>(n + 1));
    
    for (size_t i = 0; i <= m; ++i) dp[i][0] = i;
    for (size_t j = 0; j <= n; ++j) dp[0][j] = j;
    
    for (size_t i = 1; i <= m; ++i) {
        for (size_t j = 1; j <= n; ++j) {
            int cost = (s1[i-1] == s2[j-1]) ? 0 : 1;
            dp[i][j] = std::min({dp[i-1][j] + 1,
                                 dp[i][j-1] + 1,
                                 dp[i-1][j-1] + cost});
        }
    }
    
    return dp[m][n];
}

} // namespace clipboard_historian
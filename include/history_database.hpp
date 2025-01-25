#ifndef HISTORY_DATABASE_HPP
#define HISTORY_DATABASE_HPP

#include <string>
#include <vector>
#include <ctime>
#include <optional>

namespace clipboard_historian {

/**
 * @brief Represents a single clipboard history entry
 */
struct HistoryEntry {
    int id;
    std::time_t timestamp;
    std::string content;

    std::string format_timestamp() const;
};

/**
 * @brief Simple text-based database for clipboard history
 * 
 * Stores entries in a human-readable format with timestamps
 * and provides search functionality.
 */
class HistoryDatabase {
public:
    /**
     * @brief Construct database with specified file path
     * @param db_path Path to the database file
     */
    explicit HistoryDatabase(const std::string& db_path = "");

    /**
     * @brief Add new entry to the history
     * @param content Clipboard content to store
     * @return ID of the new entry
     */
    int add_entry(const std::string& content);

    /**
     * @brief Search entries by keyword
     * @param query Search query string
     * @return Vector of matching entries
     */
    std::vector<HistoryEntry> search(const std::string& query) const;

    /**
     * @brief Get the most recent entries
     * @param count Number of entries to retrieve
     * @return Vector of recent entries
     */
    std::vector<HistoryEntry> get_recent(int count) const;

    /**
     * @brief Get entry by ID
     * @param id Entry ID
     * @return Entry if found, nullopt otherwise
     */
    std::optional<HistoryEntry> get_by_id(int id) const;

    /**
     * @brief Clear all history
     */
    void clear();

    /**
     * @brief Get total number of entries
     */
    int count() const;

private:
    std::string db_path_;
    
    std::vector<HistoryEntry> load_all() const;
    void save_entry(const HistoryEntry& entry);
    std::string get_default_db_path() const;
    std::string escape_content(const std::string& content) const;
    std::string unescape_content(const std::string& content) const;
};

} // namespace clipboard_historian

#endif // HISTORY_DATABASE_HPP

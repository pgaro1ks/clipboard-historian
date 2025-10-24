#ifndef HISTORY_DATABASE_HPP
#define HISTORY_DATABASE_HPP

#include <string>
#include <vector>
#include <fstream>
#include <mutex>
#include <optional>

namespace clipboard_historian {

/**
 * @brief Represents a single clipboard history entry
 */
struct ClipboardEntry {
    std::string timestamp;
    std::string content;
    std::size_t id;

    [[nodiscard]] bool operator==(const ClipboardEntry& other) const noexcept {
        return id == other.id;
    }
};

/**
 * @brief Manages persistent storage of clipboard history
 * 
 * Provides functionality to store, search, and retrieve
 * clipboard history entries from a file-based database.
 */
class HistoryDatabase {
public:
    /**
     * @brief Construct a new History Database
     * @param dbPath Path to the database file
     */
    explicit HistoryDatabase(const std::string& dbPath);
    ~HistoryDatabase();

    // Non-copyable
    HistoryDatabase(const HistoryDatabase&) = delete;
    HistoryDatabase& operator=(const HistoryDatabase&) = delete;

    /**
     * @brief Add a new entry to the history
     * @param content The clipboard content to store
     * @return The ID of the newly created entry
     */
    std::size_t addEntry(const std::string& content);

    /**
     * @brief Search for entries containing the query string
     * @param query The search string
     * @param maxResults Maximum number of results to return (0 for unlimited)
     * @return Vector of matching entries
     */
    [[nodiscard]] std::vector<ClipboardEntry> search(
        const std::string& query,
        std::size_t maxResults = 0
    ) const;

    /**
     * @brief Get an entry by its ID
     * @param id The entry ID
     * @return The entry if found, std::nullopt otherwise
     */
    [[nodiscard]] std::optional<ClipboardEntry> getEntry(std::size_t id) const;

    /**
     * @brief Get the most recent entries
     * @param count Number of entries to retrieve
     * @return Vector of recent entries
     */
    [[nodiscard]] std::vector<ClipboardEntry> getRecent(std::size_t count) const;

    /**
     * @brief Get the total number of entries in the database
     * @return Entry count
     */
    [[nodiscard]] std::size_t getEntryCount() const noexcept;

    /**
     * @brief Clear all entries from the database
     */
    void clear();

    /**
     * @brief Check if the database is empty
     * @return true if no entries exist
     */
    [[nodiscard]] bool isEmpty() const noexcept;

    /**
     * @brief Get the database file path
     * @return Path to the database file
     */
    [[nodiscard]] const std::string& getDatabasePath() const noexcept;

private:
    void loadFromFile();
    void saveToFile() const;
    [[nodiscard]] static std::string getCurrentTimestamp();

    std::string dbPath_;
    std::vector<ClipboardEntry> entries_;
    mutable std::mutex mutex_;
    std::size_t nextId_{1};
};

} // namespace clipboard_historian

#endif // HISTORY_DATABASE_HPP

#ifndef CLIPBOARD_MONITOR_HPP
#define CLIPBOARD_MONITOR_HPP

#include <string>
#include <functional>
#include <atomic>

namespace clipboard_historian {

/**
 * @brief Monitors system clipboard for changes
 * 
 * Uses xclip on Linux to poll clipboard contents and
 * triggers callback when content changes.
 */
class ClipboardMonitor {
public:
    using ChangeCallback = std::function<void(const std::string&)>;

    ClipboardMonitor();
    ~ClipboardMonitor();

    /**
     * @brief Start monitoring clipboard changes
     * @param callback Function to call when clipboard content changes
     * @param poll_interval_ms Polling interval in milliseconds
     */
    void start(ChangeCallback callback, int poll_interval_ms = 500);

    /**
     * @brief Stop monitoring
     */
    void stop();

    /**
     * @brief Get current clipboard content
     * @return Current clipboard text content
     */
    static std::string get_clipboard_content();

    /**
     * @brief Check if monitor is running
     */
    bool is_running() const { return running_; }

private:
    std::atomic<bool> running_;
    std::string last_content_;
};

} // namespace clipboard_historian

#endif // CLIPBOARD_MONITOR_HPP

#ifndef CLIPBOARD_MONITOR_HPP
#define CLIPBOARD_MONITOR_HPP

#include <string>
#include <functional>
#include <atomic>
#include <thread>
#include <chrono>

namespace clipboard_historian {

/**
 * @brief Monitors system clipboard for changes
 * 
 * This class provides functionality to watch the system clipboard
 * and notify when content changes occur.
 */
class ClipboardMonitor {
public:
    using ClipboardCallback = std::function<void(const std::string&)>;

    ClipboardMonitor();
    ~ClipboardMonitor();

    // Non-copyable
    ClipboardMonitor(const ClipboardMonitor&) = delete;
    ClipboardMonitor& operator=(const ClipboardMonitor&) = delete;

    // Movable
    ClipboardMonitor(ClipboardMonitor&&) noexcept = default;
    ClipboardMonitor& operator=(ClipboardMonitor&&) noexcept = default;

    /**
     * @brief Start monitoring the clipboard
     * @param callback Function to call when clipboard content changes
     */
    void start(ClipboardCallback callback);

    /**
     * @brief Stop monitoring the clipboard
     */
    void stop();

    /**
     * @brief Check if the monitor is currently running
     * @return true if monitoring is active
     */
    [[nodiscard]] bool isRunning() const noexcept;

    /**
     * @brief Get the current clipboard content
     * @return Current clipboard text content
     */
    [[nodiscard]] static std::string getClipboardContent();

    /**
     * @brief Set the polling interval for clipboard checks
     * @param interval Time between clipboard checks
     */
    void setPollingInterval(std::chrono::milliseconds interval) noexcept;

    /**
     * @brief Get the current polling interval
     * @return Current polling interval
     */
    [[nodiscard]] std::chrono::milliseconds getPollingInterval() const noexcept;

private:
    void monitorLoop();

    std::atomic<bool> running_{false};
    std::thread monitorThread_;
    ClipboardCallback callback_;
    std::string lastContent_;
    std::chrono::milliseconds pollingInterval_{500};
};

} // namespace clipboard_historian

#endif // CLIPBOARD_MONITOR_HPP

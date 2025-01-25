#include "clipboard_monitor.hpp"

#include <array>
#include <memory>
#include <thread>
#include <chrono>
#include <cstdio>

namespace clipboard_historian {

ClipboardMonitor::ClipboardMonitor() : running_(false) {}

ClipboardMonitor::~ClipboardMonitor() {
    stop();
}

std::string ClipboardMonitor::get_clipboard_content() {
    std::array<char, 4096> buffer;
    std::string result;

    // Use xclip to get clipboard content
    std::unique_ptr<FILE, decltype(&pclose)> pipe(
        popen("xclip -selection clipboard -o 2>/dev/null", "r"),
        pclose
    );

    if (!pipe) {
        return "";
    }

    while (fgets(buffer.data(), buffer.size(), pipe.get()) != nullptr) {
        result += buffer.data();
    }

    // Trim trailing newline if present
    if (!result.empty() && result.back() == '\n') {
        result.pop_back();
    }

    return result;
}

void ClipboardMonitor::start(ChangeCallback callback, int poll_interval_ms) {
    if (running_) {
        return;
    }

    running_ = true;
    last_content_ = get_clipboard_content();

    // Start monitoring in a separate thread
    std::thread([this, callback, poll_interval_ms]() {
        while (running_) {
            std::this_thread::sleep_for(
                std::chrono::milliseconds(poll_interval_ms)
            );

            if (!running_) break;

            std::string current = get_clipboard_content();
            
            if (current != last_content_ && !current.empty()) {
                last_content_ = current;
                callback(current);
            }
        }
    }).detach();
}

void ClipboardMonitor::stop() {
    running_ = false;
}

} // namespace clipboard_historian

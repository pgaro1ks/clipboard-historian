#include "clipboard_monitor.hpp"
#include "utils.hpp"
#include <thread>
#include <atomic>
#include <functional>

#ifdef _WIN32
#include <windows.h>
#else
#include <cstdlib>
#include <cstdio>
#include <memory>
#include <array>
#endif

namespace clipboard_historian {

class ClipboardMonitor::Impl {
public:
    std::atomic<bool> running{false};
    std::thread monitor_thread;
    std::string last_content;
    std::function<void(const std::string&)> callback;
    std::chrono::milliseconds poll_interval{500};
    mutable std::mutex content_mutex;
    
    std::string readClipboardContent() {
        std::lock_guard<std::mutex> lock(content_mutex);
        return readClipboardContentUnsafe();
    }
    
private:
    std::string readClipboardContentUnsafe() {
#ifdef _WIN32
        if (!OpenClipboard(nullptr)) {
            return "";
        }
        
        HANDLE hData = GetClipboardData(CF_TEXT);
        if (hData == nullptr) {
            CloseClipboard();
            return "";
        }
        
        char* pszText = static_cast<char*>(GlobalLock(hData));
        if (pszText == nullptr) {
            CloseClipboard();
            return "";
        }
        
        std::string text(pszText);
        GlobalUnlock(hData);
        CloseClipboard();
        return text;
#else
        // Linux/macOS: use xclip or pbpaste
        std::array<char, 4096> buffer;
        std::string result;
        
#ifdef __APPLE__
        std::unique_ptr<FILE, decltype(&pclose)> pipe(popen("pbpaste", "r"), pclose);
#else
        std::unique_ptr<FILE, decltype(&pclose)> pipe(popen("xclip -selection clipboard -o 2>/dev/null", "r"), pclose);
#endif
        
        if (!pipe) {
            return "";
        }
        
        while (fgets(buffer.data(), buffer.size(), pipe.get()) != nullptr) {
            result += buffer.data();
        }
        
        return result;
#endif
    }
};

ClipboardMonitor::ClipboardMonitor() : pImpl(std::make_unique<Impl>()) {}

ClipboardMonitor::~ClipboardMonitor() {
    stop();
}

void ClipboardMonitor::start(std::function<void(const std::string&)> on_change) {
    if (pImpl->running.load()) {
        return;
    }
    
    pImpl->callback = std::move(on_change);
    pImpl->running.store(true);
    pImpl->last_content = pImpl->readClipboardContent();
    
    pImpl->monitor_thread = std::thread([this]() {
        while (pImpl->running.load()) {
            std::this_thread::sleep_for(pImpl->poll_interval);
            
            if (!pImpl->running.load()) break;
            
            std::string current = pImpl->readClipboardContent();
            
            if (!current.empty() && current != pImpl->last_content) {
                pImpl->last_content = current;
                if (pImpl->callback) {
                    pImpl->callback(current);
                }
            }
        }
    });
}

void ClipboardMonitor::stop() {
    pImpl->running.store(false);
    if (pImpl->monitor_thread.joinable()) {
        pImpl->monitor_thread.join();
    }
}

bool ClipboardMonitor::isRunning() const {
    return pImpl->running.load();
}

void ClipboardMonitor::setPollInterval(std::chrono::milliseconds interval) {
    pImpl->poll_interval = interval;
}

std::string ClipboardMonitor::getCurrentContent() const {
    return pImpl->readClipboardContent();
}

} // namespace clipboard_historian
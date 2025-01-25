#include "clipboard_monitor.hpp"
#include "history_database.hpp"

#include <iostream>
#include <string>
#include <cstring>
#include <thread>
#include <csignal>

using namespace clipboard_historian;

// Global flag for signal handling
static std::atomic<bool> g_running{true};

void signal_handler(int) {
    g_running = false;
}

void print_usage(const char* program_name) {
    std::cout << "Usage: " << program_name << " [OPTIONS]\n"
              << "\nOptions:\n"
              << "  --daemon, -d          Start clipboard monitoring daemon\n"
              << "  --search, -s <query>  Search clipboard history\n"
              << "  --list, -l [count]    List recent entries (default: 10)\n"
              << "  --get, -g <id>        Get entry by ID\n"
              << "  --clear               Clear all history\n"
              << "  --help, -h            Show this help message\n";
}

void run_daemon(HistoryDatabase& db) {
    std::cout << "Starting clipboard monitor daemon...\n"
              << "Press Ctrl+C to stop.\n";

    ClipboardMonitor monitor;
    
    monitor.start([&db](const std::string& content) {
        if (!content.empty()) {
            int id = db.add_entry(content);
            std::cout << "[" << id << "] Logged: " 
                      << content.substr(0, 50) 
                      << (content.length() > 50 ? "..." : "") << "\n";
        }
    });

    // Wait for signal
    while (g_running && monitor.is_running()) {
        std::this_thread::sleep_for(std::chrono::milliseconds(100));
    }

    monitor.stop();
    std::cout << "\nDaemon stopped.\n";
}

void print_entry(const HistoryEntry& entry) {
    std::cout << "[" << entry.id << "] " << entry.format_timestamp() << "\n"
              << entry.content << "\n"
              << std::string(40, '-') << "\n";
}

int main(int argc, char* argv[]) {
    // Setup signal handlers
    std::signal(SIGINT, signal_handler);
    std::signal(SIGTERM, signal_handler);

    HistoryDatabase db;

    if (argc < 2) {
        print_usage(argv[0]);
        return 1;
    }

    std::string arg = argv[1];

    if (arg == "--daemon" || arg == "-d") {
        run_daemon(db);
    }
    else if (arg == "--search" || arg == "-s") {
        if (argc < 3) {
            std::cerr << "Error: --search requires a query argument\n";
            return 1;
        }
        auto results = db.search(argv[2]);
        if (results.empty()) {
            std::cout << "No entries found.\n";
        } else {
            std::cout << "Found " << results.size() << " entries:\n\n";
            for (const auto& entry : results) {
                print_entry(entry);
            }
        }
    }
    else if (arg == "--list" || arg == "-l") {
        int count = (argc >= 3) ? std::stoi(argv[2]) : 10;
        auto entries = db.get_recent(count);
        if (entries.empty()) {
            std::cout << "No entries in history.\n";
        } else {
            std::cout << "Last " << entries.size() << " entries:\n\n";
            for (const auto& entry : entries) {
                print_entry(entry);
            }
        }
    }
    else if (arg == "--get" || arg == "-g") {
        if (argc < 3) {
            std::cerr << "Error: --get requires an ID argument\n";
            return 1;
        }
        int id = std::stoi(argv[2]);
        auto entry = db.get_by_id(id);
        if (entry) {
            print_entry(*entry);
        } else {
            std::cout << "Entry not found.\n";
        }
    }
    else if (arg == "--clear") {
        db.clear();
        std::cout << "History cleared.\n";
    }
    else if (arg == "--help" || arg == "-h") {
        print_usage(argv[0]);
    }
    else {
        std::cerr << "Unknown option: " << arg << "\n";
        print_usage(argv[0]);
        return 1;
    }

    return 0;
}

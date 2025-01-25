# clipboard-historian

A lightweight utility that automatically logs and indexes clipboard history for quick retrieval. Never lose previously copied text again.

## Features

- Monitors clipboard changes in real-time
- Logs entries with timestamps to a searchable database
- Command-line interface for searching and retrieving past entries

## Requirements

- C++17 compatible compiler (g++ 7+ or clang++ 5+)
- Linux with X11 (requires xclip for clipboard access)
- CMake 3.10+

## Installation

```bash
# Install dependencies (Ubuntu/Debian)
sudo apt-get install xclip build-essential cmake

# Build the project
mkdir build && cd build
cmake ..
make

# Or using Make directly
make
```

## Usage

### Start the clipboard monitor daemon
```bash
./clipboard-historian --daemon
```

### Search clipboard history
```bash
# Search for entries containing "example"
./clipboard-historian --search "example"

# List last 10 entries
./clipboard-historian --list 10

# Show entry by ID
./clipboard-historian --get 42
```

### Clear history
```bash
./clipboard-historian --clear
```

## Storage

Clipboard history is stored in `~/.clipboard_history.db` as a simple text-based database.

## License

MIT License

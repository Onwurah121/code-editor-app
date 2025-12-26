# Code Editor

A simple yet functional code editor built from scratch using C and the Win32 API.

## Features

- **File Operations**: Open, save, and create new files (supports up to 1MB)
- **Text Editing**: Insert/delete characters, multi-line editing
- **Cursor Navigation**: Arrow keys, Home/End, mouse click positioning
- **Clipboard**: Copy/Paste (Ctrl+C/V)
- **Line Numbers**: Displayed in left gutter
- **Syntax Highlighting**: Go language support (keywords, types, strings, comments, numbers)
- **Search**: Find text with F3/Shift+F3 navigation

## Keyboard Shortcuts

| Shortcut | Action |
|----------|--------|
| Ctrl+N | New file |
| Ctrl+O | Open file |
| Ctrl+S | Save file |
| Ctrl+Shift+S | Save As |
| Ctrl+C | Copy |
| Ctrl+V | Paste |
| Ctrl+X | Cut |
| Ctrl+F | Find |
| F3 | Find next |
| Shift+F3 | Find previous |
| Home | Go to line start |
| End | Go to line end |
| Tab | Insert 4 spaces |

## Building

### Requirements

- MinGW-w64 (GCC for Windows)
- Windows OS

### Install MinGW-w64

1. Download from: https://github.com/niXman/mingw-builds-binaries/releases
2. Extract to `C:\mingw64`
3. Add `C:\mingw64\bin` to your PATH

### Compile

```bash
cd c:\Users\HP\Desktop\editor-app
mingw32-make
```

Or manually:

```bash
gcc -Wall -Wextra -O2 -std=c99 -o editor.exe main.c editor.c buffer.c cursor.c lexer.c search.c file_io.c -lgdi32 -luser32 -lcomdlg32 -mwindows
```

### Run

```bash
.\editor.exe
```

## Project Structure

```
editor-app/
├── main.c       # Application entry point, window, menu
├── editor.c/h   # Editor widget (rendering, input)
├── buffer.c/h   # Gap buffer for text storage
├── cursor.c/h   # Cursor movement
├── lexer.c/h    # Syntax highlighting
├── search.c/h   # Find functionality
├── file_io.c/h  # File dialogs
├── Makefile     # Build configuration
└── README.md    # This file
```

## Architecture

The editor uses a **gap buffer** data structure for efficient text editing:
- O(1) insertions and deletions at cursor position
- Memory efficient for large files

The Win32 API provides:
- Native Windows look and feel
- Hardware-accelerated GDI rendering
- System clipboard integration
- Native file dialogs

## License

MIT License - Feel free to use and modify.

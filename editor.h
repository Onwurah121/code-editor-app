#ifndef EDITOR_H
#define EDITOR_H

#include <windows.h>
#include "buffer.h"
#include "cursor.h"
#include "search.h"

// Editor class name
#define EDITOR_CLASS_NAME "CodeEditorControl"

// Editor state
typedef struct {
    GapBuffer *buffer;
    Cursor cursor;
    SearchState search;
    
    // Display settings
    HFONT font;
    int char_width;
    int char_height;
    int line_number_width;  // Width of line number gutter
    
    // Scroll position
    int scroll_x;
    int scroll_y;
    
    // View dimensions (in characters)
    int visible_cols;
    int visible_rows;
    
    // Current file
    char filename[MAX_PATH];
    bool modified;
    
    // Colors
    COLORREF bg_color;
    COLORREF text_color;
    COLORREF line_number_color;
    COLORREF line_number_bg;
    COLORREF cursor_color;
    COLORREF selection_color;
    COLORREF search_highlight_color;
} EditorState;

// Register the editor window class
BOOL editor_register_class(HINSTANCE hInstance);

// Create an editor control
HWND editor_create(HWND parent, HINSTANCE hInstance, int x, int y, int width, int height);

// Get editor state from window handle
EditorState* editor_get_state(HWND hwnd);

// File operations
BOOL editor_open_file(HWND hwnd, const char *filename);
BOOL editor_save_file(HWND hwnd, const char *filename);
BOOL editor_new_file(HWND hwnd);

// Clipboard operations
void editor_copy(HWND hwnd);
void editor_paste(HWND hwnd);
void editor_cut(HWND hwnd);

// Search operations
void editor_find(HWND hwnd, const char *query);
void editor_find_next(HWND hwnd);
void editor_find_prev(HWND hwnd);

// Update window title
void editor_update_title(HWND main_window, EditorState *state);

#endif // EDITOR_H

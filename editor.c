#include "editor.h"
#include "lexer.h"
#include "file_io.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <windowsx.h>

// Constants
#define LINE_NUMBER_PADDING 10
#define INITIAL_BUFFER_SIZE 4096
#define TAB_SIZE 4

// Forward declarations
static LRESULT CALLBACK EditorWndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam);
static void editor_paint(HWND hwnd, EditorState *state);
static void editor_handle_char(HWND hwnd, EditorState *state, WPARAM wParam);
static void editor_handle_keydown(HWND hwnd, EditorState *state, WPARAM wParam);
static void editor_handle_mouse(HWND hwnd, EditorState *state, int x, int y);
static void editor_scroll_to_cursor(HWND hwnd, EditorState *state);
static void editor_update_scrollbars(HWND hwnd, EditorState *state);
static void editor_recalc_layout(HWND hwnd, EditorState *state);

// Register editor window class
BOOL editor_register_class(HINSTANCE hInstance) {
    WNDCLASSEXA wc = {0};
    wc.cbSize = sizeof(WNDCLASSEXA);
    wc.style = CS_HREDRAW | CS_VREDRAW | CS_DBLCLKS;
    wc.lpfnWndProc = EditorWndProc;
    wc.cbClsExtra = 0;
    wc.cbWndExtra = sizeof(EditorState*);
    wc.hInstance = hInstance;
    wc.hCursor = LoadCursor(NULL, IDC_IBEAM);
    wc.hbrBackground = NULL;
    wc.lpszMenuName = NULL;
    wc.lpszClassName = EDITOR_CLASS_NAME;
    
    return RegisterClassExA(&wc) != 0;
}

// Create editor control
HWND editor_create(HWND parent, HINSTANCE hInstance, int x, int y, int width, int height) {
    HWND hwnd = CreateWindowExA(
        WS_EX_CLIENTEDGE,
        EDITOR_CLASS_NAME,
        "",
        WS_CHILD | WS_VISIBLE | WS_VSCROLL | WS_HSCROLL,
        x, y, width, height,
        parent,
        NULL,
        hInstance,
        NULL
    );
    
    return hwnd;
}

// Get editor state
EditorState* editor_get_state(HWND hwnd) {
    return (EditorState*)GetWindowLongPtr(hwnd, 0);
}

// Initialize editor state
static EditorState* editor_init_state(HWND hwnd) {
    EditorState *state = (EditorState*)calloc(1, sizeof(EditorState));
    if (!state) return NULL;
    
    // Create buffer
    state->buffer = buffer_create(INITIAL_BUFFER_SIZE);
    if (!state->buffer) {
        free(state);
        return NULL;
    }
    
    // Initialize cursor
    cursor_init(&state->cursor);
    
    // Initialize search
    search_init(&state->search);
    
    // Create font (Consolas or Courier New)
    HDC hdc = GetDC(hwnd);
    state->font = CreateFontA(
        -MulDiv(11, GetDeviceCaps(hdc, LOGPIXELSY), 72),  // 11pt
        0, 0, 0,
        FW_NORMAL,
        FALSE, FALSE, FALSE,
        ANSI_CHARSET,
        OUT_DEFAULT_PRECIS,
        CLIP_DEFAULT_PRECIS,
        CLEARTYPE_QUALITY,
        FIXED_PITCH | FF_MODERN,
        "Consolas"
    );
    
    // Calculate character dimensions
    HFONT oldFont = (HFONT)SelectObject(hdc, state->font);
    TEXTMETRICA tm;
    GetTextMetricsA(hdc, &tm);
    state->char_width = tm.tmAveCharWidth;
    state->char_height = tm.tmHeight;
    SelectObject(hdc, oldFont);
    ReleaseDC(hwnd, hdc);
    
    // Set colors (dark theme)
    state->bg_color = RGB(30, 30, 30);
    state->text_color = RGB(212, 212, 212);
    state->line_number_color = RGB(133, 133, 133);
    state->line_number_bg = RGB(37, 37, 37);
    state->cursor_color = RGB(255, 255, 255);
    state->selection_color = RGB(38, 79, 120);
    state->search_highlight_color = RGB(100, 100, 0);
    
    // Initialize other fields
    state->scroll_x = 0;
    state->scroll_y = 0;
    state->filename[0] = '\0';
    state->modified = false;
    
    return state;
}

// Free editor state
static void editor_free_state(EditorState *state) {
    if (state) {
        if (state->buffer) buffer_free(state->buffer);
        if (state->font) DeleteObject(state->font);
        free(state);
    }
}

// Window procedure
static LRESULT CALLBACK EditorWndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    EditorState *state = editor_get_state(hwnd);
    
    switch (msg) {
        case WM_CREATE: {
            state = editor_init_state(hwnd);
            SetWindowLongPtr(hwnd, 0, (LONG_PTR)state);
            return 0;
        }
        
        case WM_DESTROY: {
            editor_free_state(state);
            SetWindowLongPtr(hwnd, 0, 0);
            return 0;
        }
        
        case WM_SIZE: {
            if (state) {
                editor_recalc_layout(hwnd, state);
                editor_update_scrollbars(hwnd, state);
            }
            return 0;
        }
        
        case WM_PAINT: {
            if (state) {
                editor_paint(hwnd, state);
            }
            return 0;
        }
        
        case WM_ERASEBKGND:
            return 1;  // Prevent flicker
        
        case WM_CHAR: {
            if (state && wParam >= 32) {
                editor_handle_char(hwnd, state, wParam);
            }
            return 0;
        }
        
        case WM_KEYDOWN: {
            if (state) {
                editor_handle_keydown(hwnd, state, wParam);
            }
            return 0;
        }
        
        case WM_LBUTTONDOWN: {
            SetFocus(hwnd);
            if (state) {
                int x = GET_X_LPARAM(lParam);
                int y = GET_Y_LPARAM(lParam);
                editor_handle_mouse(hwnd, state, x, y);
            }
            return 0;
        }
        
        case WM_MOUSEWHEEL: {
            if (state) {
                int delta = GET_WHEEL_DELTA_WPARAM(wParam);
                state->scroll_y -= (delta / WHEEL_DELTA) * 3;
                
                // Clamp scroll
                int max_scroll = (int)buffer_line_count(state->buffer) - state->visible_rows + 1;
                if (max_scroll < 0) max_scroll = 0;
                if (state->scroll_y < 0) state->scroll_y = 0;
                if (state->scroll_y > max_scroll) state->scroll_y = max_scroll;
                
                editor_update_scrollbars(hwnd, state);
                InvalidateRect(hwnd, NULL, FALSE);
            }
            return 0;
        }
        
        case WM_VSCROLL: {
            if (state) {
                SCROLLINFO si = {sizeof(si), SIF_ALL};
                GetScrollInfo(hwnd, SB_VERT, &si);
                
                switch (LOWORD(wParam)) {
                    case SB_LINEUP: si.nPos--; break;
                    case SB_LINEDOWN: si.nPos++; break;
                    case SB_PAGEUP: si.nPos -= si.nPage; break;
                    case SB_PAGEDOWN: si.nPos += si.nPage; break;
                    case SB_THUMBTRACK: si.nPos = si.nTrackPos; break;
                }
                
                state->scroll_y = si.nPos;
                editor_update_scrollbars(hwnd, state);
                InvalidateRect(hwnd, NULL, FALSE);
            }
            return 0;
        }
        
        case WM_HSCROLL: {
            if (state) {
                SCROLLINFO si = {sizeof(si), SIF_ALL};
                GetScrollInfo(hwnd, SB_HORZ, &si);
                
                switch (LOWORD(wParam)) {
                    case SB_LINELEFT: si.nPos--; break;
                    case SB_LINERIGHT: si.nPos++; break;
                    case SB_PAGELEFT: si.nPos -= si.nPage; break;
                    case SB_PAGERIGHT: si.nPos += si.nPage; break;
                    case SB_THUMBTRACK: si.nPos = si.nTrackPos; break;
                }
                
                state->scroll_x = si.nPos;
                editor_update_scrollbars(hwnd, state);
                InvalidateRect(hwnd, NULL, FALSE);
            }
            return 0;
        }
        
        case WM_SETFOCUS: {
            CreateCaret(hwnd, NULL, 2, state ? state->char_height : 16);
            ShowCaret(hwnd);
            InvalidateRect(hwnd, NULL, FALSE);
            return 0;
        }
        
        case WM_KILLFOCUS: {
            DestroyCaret();
            InvalidateRect(hwnd, NULL, FALSE);
            return 0;
        }
    }
    
    return DefWindowProc(hwnd, msg, wParam, lParam);
}

// Recalculate layout
static void editor_recalc_layout(HWND hwnd, EditorState *state) {
    RECT rect;
    GetClientRect(hwnd, &rect);
    
    // Calculate line number width (enough for 4 digits + padding)
    size_t line_count = buffer_line_count(state->buffer);
    int digits = 1;
    while (line_count >= 10) { line_count /= 10; digits++; }
    if (digits < 4) digits = 4;
    state->line_number_width = digits * state->char_width + LINE_NUMBER_PADDING * 2;
    
    // Calculate visible area
    int edit_width = rect.right - state->line_number_width;
    state->visible_cols = edit_width / state->char_width;
    state->visible_rows = rect.bottom / state->char_height;
}

// Update scrollbars
static void editor_update_scrollbars(HWND hwnd, EditorState *state) {
    size_t line_count = buffer_line_count(state->buffer);
    
    // Vertical scrollbar
    SCROLLINFO si = {0};
    si.cbSize = sizeof(si);
    si.fMask = SIF_RANGE | SIF_PAGE | SIF_POS;
    si.nMin = 0;
    si.nMax = (int)line_count;
    si.nPage = state->visible_rows;
    si.nPos = state->scroll_y;
    SetScrollInfo(hwnd, SB_VERT, &si, TRUE);
    
    // Horizontal scrollbar (max line length)
    size_t max_len = 0;
    for (size_t i = 0; i < line_count; i++) {
        size_t len = buffer_line_length(state->buffer, i);
        if (len > max_len) max_len = len;
    }
    
    si.nMax = (int)max_len;
    si.nPage = state->visible_cols;
    si.nPos = state->scroll_x;
    SetScrollInfo(hwnd, SB_HORZ, &si, TRUE);
}

// Paint the editor
static void editor_paint(HWND hwnd, EditorState *state) {
    PAINTSTRUCT ps;
    HDC hdc = BeginPaint(hwnd, &ps);
    
    RECT rect;
    GetClientRect(hwnd, &rect);
    
    // Double buffer
    HDC memDC = CreateCompatibleDC(hdc);
    HBITMAP memBitmap = CreateCompatibleBitmap(hdc, rect.right, rect.bottom);
    HBITMAP oldBitmap = (HBITMAP)SelectObject(memDC, memBitmap);
    
    // Fill background
    HBRUSH bgBrush = CreateSolidBrush(state->bg_color);
    FillRect(memDC, &rect, bgBrush);
    DeleteObject(bgBrush);
    
    // Draw line number gutter
    RECT gutterRect = {0, 0, state->line_number_width, rect.bottom};
    HBRUSH gutterBrush = CreateSolidBrush(state->line_number_bg);
    FillRect(memDC, &gutterRect, gutterBrush);
    DeleteObject(gutterBrush);
    
    // Set up font
    HFONT oldFont = (HFONT)SelectObject(memDC, state->font);
    SetBkMode(memDC, TRANSPARENT);
    
    // Draw visible lines
    size_t line_count = buffer_line_count(state->buffer);
    int y = 0;
    
    for (int i = 0; i < state->visible_rows + 1 && (size_t)(state->scroll_y + i) < line_count; i++) {
        size_t line_num = state->scroll_y + i;
        
        // Draw line number
        char lineNumStr[32];
        snprintf(lineNumStr, sizeof(lineNumStr), "%zu", line_num + 1);
        SetTextColor(memDC, state->line_number_color);
        
        RECT numRect = {0, y, state->line_number_width - LINE_NUMBER_PADDING, y + state->char_height};
        DrawTextA(memDC, lineNumStr, -1, &numRect, DT_RIGHT | DT_SINGLELINE | DT_VCENTER);
        
        // Get line content
        char lineBuf[4096];
        buffer_get_line(state->buffer, line_num, lineBuf, sizeof(lineBuf));
        
        // Tokenize for syntax highlighting
        EditorToken tokens[MAX_TOKENS_PER_LINE];
        int token_count = lexer_tokenize_line(lineBuf, tokens, MAX_TOKENS_PER_LINE);
        
        // Draw line content with syntax highlighting
        int x = state->line_number_width - state->scroll_x * state->char_width;
        int line_len = (int)strlen(lineBuf);
        
        if (token_count > 0) {
            // Draw with tokens
            int pos = 0;
            for (int t = 0; t < token_count; t++) {
                // Draw any normal text before this token
                if (tokens[t].start > pos) {
                    SetTextColor(memDC, state->text_color);
                    for (int j = pos; j < tokens[t].start; j++) {
                        char ch[2] = {lineBuf[j], '\0'};
                        TextOutA(memDC, x + j * state->char_width, y, ch, 1);
                    }
                }
                
                // Draw token
                SetTextColor(memDC, lexer_get_color(tokens[t].type));
                for (int j = tokens[t].start; j < tokens[t].end; j++) {
                    // Highlight search matches
                    if (search_is_match_at(&state->search, line_num, j)) {
                        RECT hlRect = {x + j * state->char_width, y,
                                       x + (j + 1) * state->char_width, y + state->char_height};
                        HBRUSH hlBrush = CreateSolidBrush(state->search_highlight_color);
                        FillRect(memDC, &hlRect, hlBrush);
                        DeleteObject(hlBrush);
                    }
                    
                    char ch[2] = {lineBuf[j], '\0'};
                    TextOutA(memDC, x + j * state->char_width, y, ch, 1);
                }
                
                pos = tokens[t].end;
            }
            
            // Draw any remaining text
            if (pos < line_len) {
                SetTextColor(memDC, state->text_color);
                for (int j = pos; j < line_len; j++) {
                    char ch[2] = {lineBuf[j], '\0'};
                    TextOutA(memDC, x + j * state->char_width, y, ch, 1);
                }
            }
        } else {
            // No tokens, draw plain text
            SetTextColor(memDC, state->text_color);
            TextOutA(memDC, x, y, lineBuf, line_len);
        }
        
        y += state->char_height;
    }
    
    // Draw cursor
    if (GetFocus() == hwnd) {
        int cursor_x = state->line_number_width + 
                       ((int)state->cursor.col - state->scroll_x) * state->char_width;
        int cursor_y = ((int)state->cursor.row - state->scroll_y) * state->char_height;
        
        if (cursor_y >= 0 && cursor_y < rect.bottom) {
            SetCaretPos(cursor_x, cursor_y);
        }
    }
    
    // Blit to screen
    BitBlt(hdc, 0, 0, rect.right, rect.bottom, memDC, 0, 0, SRCCOPY);
    
    // Cleanup
    SelectObject(memDC, oldFont);
    SelectObject(memDC, oldBitmap);
    DeleteObject(memBitmap);
    DeleteDC(memDC);
    
    EndPaint(hwnd, &ps);
}

// Handle character input
static void editor_handle_char(HWND hwnd, EditorState *state, WPARAM wParam) {
    char c = (char)wParam;
    
    // Sync gap to cursor position
    cursor_sync_gap(&state->cursor, state->buffer);
    
    // Insert character
    buffer_insert_char(state->buffer, c);
    
    // Move cursor right
    state->cursor.col++;
    state->cursor.preferred_col = state->cursor.col;
    state->modified = true;
    
    // Scroll and redraw
    editor_scroll_to_cursor(hwnd, state);
    editor_update_scrollbars(hwnd, state);
    InvalidateRect(hwnd, NULL, FALSE);
    
    // Update title
    HWND parent = GetParent(hwnd);
    if (parent) editor_update_title(parent, state);
}

// Handle special keys
static void editor_handle_keydown(HWND hwnd, EditorState *state, WPARAM wParam) {
    bool ctrl = (GetKeyState(VK_CONTROL) & 0x8000) != 0;
    
    switch (wParam) {
        case VK_UP:
            cursor_move_up(&state->cursor, state->buffer);
            break;
            
        case VK_DOWN:
            cursor_move_down(&state->cursor, state->buffer);
            break;
            
        case VK_LEFT:
            cursor_move_left(&state->cursor, state->buffer);
            break;
            
        case VK_RIGHT:
            cursor_move_right(&state->cursor, state->buffer);
            break;
            
        case VK_HOME:
            cursor_move_home(&state->cursor);
            break;
            
        case VK_END:
            cursor_move_end(&state->cursor, state->buffer);
            break;
            
        case VK_BACK:  // Backspace
            cursor_sync_gap(&state->cursor, state->buffer);
            if (state->cursor.col > 0) {
                buffer_delete_char_before(state->buffer);
                state->cursor.col--;
            } else if (state->cursor.row > 0) {
                // Join with previous line
                size_t prev_line_len = buffer_line_length(state->buffer, state->cursor.row - 1);
                buffer_delete_char_before(state->buffer);  // Delete newline
                state->cursor.row--;
                state->cursor.col = prev_line_len;
            }
            state->cursor.preferred_col = state->cursor.col;
            state->modified = true;
            break;
            
        case VK_DELETE:
            cursor_sync_gap(&state->cursor, state->buffer);
            buffer_delete_char_after(state->buffer);
            state->modified = true;
            break;
            
        case VK_RETURN:  // Enter
            cursor_sync_gap(&state->cursor, state->buffer);
            buffer_insert_char(state->buffer, '\n');
            state->cursor.row++;
            state->cursor.col = 0;
            state->cursor.preferred_col = 0;
            state->modified = true;
            break;
            
        case VK_TAB:
            cursor_sync_gap(&state->cursor, state->buffer);
            for (int i = 0; i < TAB_SIZE; i++) {
                buffer_insert_char(state->buffer, ' ');
            }
            state->cursor.col += TAB_SIZE;
            state->cursor.preferred_col = state->cursor.col;
            state->modified = true;
            break;
            
        case 'C':
            if (ctrl) editor_copy(hwnd);
            return;
            
        case 'V':
            if (ctrl) editor_paste(hwnd);
            return;
            
        case 'X':
            if (ctrl) editor_cut(hwnd);
            return;
            
        case VK_F3:
            if (GetKeyState(VK_SHIFT) & 0x8000) {
                editor_find_prev(hwnd);
            } else {
                editor_find_next(hwnd);
            }
            break;
            
        default:
            return;
    }
    
    editor_scroll_to_cursor(hwnd, state);
    editor_update_scrollbars(hwnd, state);
    InvalidateRect(hwnd, NULL, FALSE);
    
    HWND parent = GetParent(hwnd);
    if (parent && state->modified) editor_update_title(parent, state);
}

// Handle mouse click
static void editor_handle_mouse(HWND hwnd, EditorState *state, int x, int y) {
    // Don't handle clicks in line number gutter
    if (x < state->line_number_width) return;
    
    // Calculate row and column
    int row = state->scroll_y + y / state->char_height;
    int col = state->scroll_x + (x - state->line_number_width) / state->char_width;
    
    if (row < 0) row = 0;
    if (col < 0) col = 0;
    
    cursor_set_position(&state->cursor, row, col, state->buffer);
    
    InvalidateRect(hwnd, NULL, FALSE);
}

// Scroll to keep cursor visible
static void editor_scroll_to_cursor(HWND hwnd, EditorState *state) {
    (void)hwnd;  // Unused
    int row = (int)state->cursor.row;
    int col = (int)state->cursor.col;
    
    // Vertical scroll
    if (row < state->scroll_y) {
        state->scroll_y = row;
    } else if (row >= state->scroll_y + state->visible_rows) {
        state->scroll_y = row - state->visible_rows + 1;
    }
    
    // Horizontal scroll
    if (col < state->scroll_x) {
        state->scroll_x = col;
    } else if (col >= state->scroll_x + state->visible_cols) {
        state->scroll_x = col - state->visible_cols + 1;
    }
}

// File operations
BOOL editor_open_file(HWND hwnd, const char *filename) {
    EditorState *state = editor_get_state(hwnd);
    if (!state) return FALSE;
    
    if (buffer_load_file(state->buffer, filename)) {
        strncpy(state->filename, filename, MAX_PATH - 1);
        state->filename[MAX_PATH - 1] = '\0';
        state->modified = false;
        
        cursor_init(&state->cursor);
        state->scroll_x = 0;
        state->scroll_y = 0;
        search_clear(&state->search);
        
        editor_recalc_layout(hwnd, state);
        editor_update_scrollbars(hwnd, state);
        InvalidateRect(hwnd, NULL, FALSE);
        
        return TRUE;
    }
    return FALSE;
}

BOOL editor_save_file(HWND hwnd, const char *filename) {
    EditorState *state = editor_get_state(hwnd);
    if (!state) return FALSE;
    
    if (buffer_save_file(state->buffer, filename)) {
        if (filename && filename[0]) {
            strncpy(state->filename, filename, MAX_PATH - 1);
            state->filename[MAX_PATH - 1] = '\0';
        }
        state->modified = false;
        return TRUE;
    }
    return FALSE;
}

BOOL editor_new_file(HWND hwnd) {
    EditorState *state = editor_get_state(hwnd);
    if (!state) return FALSE;
    
    // Clear buffer
    buffer_free(state->buffer);
    state->buffer = buffer_create(INITIAL_BUFFER_SIZE);
    if (!state->buffer) return FALSE;
    
    state->filename[0] = '\0';
    state->modified = false;
    
    cursor_init(&state->cursor);
    state->scroll_x = 0;
    state->scroll_y = 0;
    search_clear(&state->search);
    
    editor_recalc_layout(hwnd, state);
    editor_update_scrollbars(hwnd, state);
    InvalidateRect(hwnd, NULL, FALSE);
    
    return TRUE;
}

// Clipboard operations
void editor_copy(HWND hwnd) {
    EditorState *state = editor_get_state(hwnd);
    if (!state) return;
    
    // For now, copy entire buffer (selection not implemented)
    size_t len;
    char *text = buffer_get_text(state->buffer, &len);
    if (!text) return;
    
    if (OpenClipboard(hwnd)) {
        EmptyClipboard();
        
        HGLOBAL hMem = GlobalAlloc(GMEM_MOVEABLE, len + 1);
        if (hMem) {
            char *pMem = (char*)GlobalLock(hMem);
            memcpy(pMem, text, len + 1);
            GlobalUnlock(hMem);
            
            SetClipboardData(CF_TEXT, hMem);
        }
        
        CloseClipboard();
    }
    
    free(text);
}

void editor_paste(HWND hwnd) {
    EditorState *state = editor_get_state(hwnd);
    if (!state) return;
    
    if (OpenClipboard(hwnd)) {
        HANDLE hData = GetClipboardData(CF_TEXT);
        if (hData) {
            char *text = (char*)GlobalLock(hData);
            if (text) {
                cursor_sync_gap(&state->cursor, state->buffer);
                
                // Insert text, converting \r\n to \n
                while (*text) {
                    if (*text == '\r') {
                        text++;
                        continue;
                    }
                    buffer_insert_char(state->buffer, *text);
                    if (*text == '\n') {
                        state->cursor.row++;
                        state->cursor.col = 0;
                    } else {
                        state->cursor.col++;
                    }
                    text++;
                }
                
                state->cursor.preferred_col = state->cursor.col;
                state->modified = true;
                
                GlobalUnlock(hData);
            }
        }
        CloseClipboard();
    }
    
    editor_scroll_to_cursor(hwnd, state);
    editor_update_scrollbars(hwnd, state);
    InvalidateRect(hwnd, NULL, FALSE);
    
    HWND parent = GetParent(hwnd);
    if (parent) editor_update_title(parent, state);
}

void editor_cut(HWND hwnd) {
    // For now, just copy (selection not implemented)
    editor_copy(hwnd);
}

// Search operations
void editor_find(HWND hwnd, const char *query) {
    EditorState *state = editor_get_state(hwnd);
    if (!state) return;
    
    search_find(&state->search, state->buffer, query);
    
    // Jump to first match
    SearchMatch *match = search_get_current(&state->search);
    if (match) {
        cursor_set_position(&state->cursor, match->row, match->col, state->buffer);
        editor_scroll_to_cursor(hwnd, state);
    }
    
    editor_update_scrollbars(hwnd, state);
    InvalidateRect(hwnd, NULL, FALSE);
}

void editor_find_next(HWND hwnd) {
    EditorState *state = editor_get_state(hwnd);
    if (!state) return;
    
    if (search_next(&state->search)) {
        SearchMatch *match = search_get_current(&state->search);
        if (match) {
            cursor_set_position(&state->cursor, match->row, match->col, state->buffer);
            editor_scroll_to_cursor(hwnd, state);
        }
    }
    
    InvalidateRect(hwnd, NULL, FALSE);
}

void editor_find_prev(HWND hwnd) {
    EditorState *state = editor_get_state(hwnd);
    if (!state) return;
    
    if (search_prev(&state->search)) {
        SearchMatch *match = search_get_current(&state->search);
        if (match) {
            cursor_set_position(&state->cursor, match->row, match->col, state->buffer);
            editor_scroll_to_cursor(hwnd, state);
        }
    }
    
    InvalidateRect(hwnd, NULL, FALSE);
}

// Update window title
void editor_update_title(HWND main_window, EditorState *state) {
    char title[512];
    const char *name = state->filename[0] ? file_basename(state->filename) : "Untitled";
    snprintf(title, sizeof(title), "%s%s - Code Editor", 
             state->modified ? "*" : "", name);
    SetWindowTextA(main_window, title);
}

/*
 * Code Editor - A simple code editor built with C and Win32 API
 * 
 * Features:
 * - File open/save operations (supports files up to 1MB)
 * - Text editing with cursor movement
 * - Line numbers
 * - Syntax highlighting for Go
 * - Search functionality (Ctrl+F)
 * - Copy/Paste (Ctrl+C/V)
 */

#define _CRT_SECURE_NO_WARNINGS

#include <windows.h>
#include <commctrl.h>
#include <commdlg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "editor.h"
#include "file_io.h"

// Menu IDs
#define ID_FILE_NEW     1001
#define ID_FILE_OPEN    1002
#define ID_FILE_SAVE    1003
#define ID_FILE_SAVEAS  1004
#define ID_FILE_EXIT    1005
#define ID_EDIT_COPY    1101
#define ID_EDIT_PASTE   1102
#define ID_EDIT_CUT     1103
#define ID_SEARCH_FIND  1201

// Window class name
#define MAIN_CLASS_NAME "CodeEditorMainWindow"

// Global handles
static HWND g_hwndMain = NULL;
static HWND g_hwndEditor = NULL;
static HWND g_hwndSearchDlg = NULL;
static HINSTANCE g_hInstance = NULL;

// Forward declarations
static LRESULT CALLBACK MainWndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam);
static INT_PTR CALLBACK SearchDlgProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam);
static HMENU CreateMainMenu(void);
static void ShowSearchDialog(HWND parent);
static void HandleMenuCommand(HWND hwnd, int id);
static void SaveFile(HWND hwnd, BOOL saveAs);

// Main entry point
int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE hPrevInstance, LPSTR lpCmdLine, int nCmdShow) {
    (void)hPrevInstance;
    (void)lpCmdLine;
    
    g_hInstance = hInstance;
    
    // Initialize common controls (for better visuals)
    INITCOMMONCONTROLSEX icex = {sizeof(icex), ICC_STANDARD_CLASSES};
    InitCommonControlsEx(&icex);
    
    // Register main window class
    WNDCLASSEXA wc = {0};
    wc.cbSize = sizeof(WNDCLASSEXA);
    wc.style = CS_HREDRAW | CS_VREDRAW;
    wc.lpfnWndProc = MainWndProc;
    wc.hInstance = hInstance;
    wc.hIcon = LoadIcon(NULL, IDI_APPLICATION);
    wc.hCursor = LoadCursor(NULL, IDC_ARROW);
    wc.hbrBackground = (HBRUSH)(COLOR_WINDOW + 1);
    wc.lpszClassName = MAIN_CLASS_NAME;
    wc.hIconSm = LoadIcon(NULL, IDI_APPLICATION);
    
    if (!RegisterClassExA(&wc)) {
        MessageBoxA(NULL, "Failed to register main window class", "Error", MB_ICONERROR);
        return 1;
    }
    
    // Register editor class
    if (!editor_register_class(hInstance)) {
        MessageBoxA(NULL, "Failed to register editor class", "Error", MB_ICONERROR);
        return 1;
    }
    
    // Create main window
    g_hwndMain = CreateWindowExA(
        0,
        MAIN_CLASS_NAME,
        "Untitled - Code Editor",
        WS_OVERLAPPEDWINDOW,
        CW_USEDEFAULT, CW_USEDEFAULT,
        1024, 768,
        NULL,
        CreateMainMenu(),
        hInstance,
        NULL
    );
    
    if (!g_hwndMain) {
        MessageBoxA(NULL, "Failed to create main window", "Error", MB_ICONERROR);
        return 1;
    }
    
    ShowWindow(g_hwndMain, nCmdShow);
    UpdateWindow(g_hwndMain);
    
    // Create accelerator table for keyboard shortcuts
    ACCEL accels[] = {
        { FCONTROL | FVIRTKEY, 'N', ID_FILE_NEW },
        { FCONTROL | FVIRTKEY, 'O', ID_FILE_OPEN },
        { FCONTROL | FVIRTKEY, 'S', ID_FILE_SAVE },
        { FCONTROL | FSHIFT | FVIRTKEY, 'S', ID_FILE_SAVEAS },
        { FCONTROL | FVIRTKEY, 'C', ID_EDIT_COPY },
        { FCONTROL | FVIRTKEY, 'V', ID_EDIT_PASTE },
        { FCONTROL | FVIRTKEY, 'X', ID_EDIT_CUT },
        { FCONTROL | FVIRTKEY, 'F', ID_SEARCH_FIND },
    };
    HACCEL hAccel = CreateAcceleratorTableA(accels, sizeof(accels) / sizeof(accels[0]));
    
    // Message loop
    MSG msg;
    while (GetMessage(&msg, NULL, 0, 0)) {
        if (!TranslateAccelerator(g_hwndMain, hAccel, &msg)) {
            // Don't handle search dialog messages with accelerators
            if (!g_hwndSearchDlg || !IsDialogMessage(g_hwndSearchDlg, &msg)) {
                TranslateMessage(&msg);
                DispatchMessage(&msg);
            }
        }
    }
    
    DestroyAcceleratorTable(hAccel);
    return (int)msg.wParam;
}

// Create the main menu
static HMENU CreateMainMenu(void) {
    HMENU hMenu = CreateMenu();
    
    // File menu
    HMENU hFileMenu = CreatePopupMenu();
    AppendMenuA(hFileMenu, MF_STRING, ID_FILE_NEW, "New\tCtrl+N");
    AppendMenuA(hFileMenu, MF_STRING, ID_FILE_OPEN, "Open...\tCtrl+O");
    AppendMenuA(hFileMenu, MF_SEPARATOR, 0, NULL);
    AppendMenuA(hFileMenu, MF_STRING, ID_FILE_SAVE, "Save\tCtrl+S");
    AppendMenuA(hFileMenu, MF_STRING, ID_FILE_SAVEAS, "Save As...\tCtrl+Shift+S");
    AppendMenuA(hFileMenu, MF_SEPARATOR, 0, NULL);
    AppendMenuA(hFileMenu, MF_STRING, ID_FILE_EXIT, "Exit");
    AppendMenuA(hMenu, MF_POPUP, (UINT_PTR)hFileMenu, "File");
    
    // Edit menu
    HMENU hEditMenu = CreatePopupMenu();
    AppendMenuA(hEditMenu, MF_STRING, ID_EDIT_CUT, "Cut\tCtrl+X");
    AppendMenuA(hEditMenu, MF_STRING, ID_EDIT_COPY, "Copy\tCtrl+C");
    AppendMenuA(hEditMenu, MF_STRING, ID_EDIT_PASTE, "Paste\tCtrl+V");
    AppendMenuA(hMenu, MF_POPUP, (UINT_PTR)hEditMenu, "Edit");
    
    // Search menu
    HMENU hSearchMenu = CreatePopupMenu();
    AppendMenuA(hSearchMenu, MF_STRING, ID_SEARCH_FIND, "Find...\tCtrl+F");
    AppendMenuA(hMenu, MF_POPUP, (UINT_PTR)hSearchMenu, "Search");
    
    return hMenu;
}

// Main window procedure
static LRESULT CALLBACK MainWndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    switch (msg) {
        case WM_CREATE: {
            // Create editor control filling the client area
            RECT rect;
            GetClientRect(hwnd, &rect);
            
            g_hwndEditor = editor_create(hwnd, g_hInstance, 0, 0, rect.right, rect.bottom);
            if (!g_hwndEditor) {
                MessageBoxA(hwnd, "Failed to create editor", "Error", MB_ICONERROR);
                return -1;
            }
            
            SetFocus(g_hwndEditor);
            return 0;
        }
        
        case WM_SIZE: {
            // Resize editor to fill client area
            if (g_hwndEditor) {
                RECT rect;
                GetClientRect(hwnd, &rect);
                SetWindowPos(g_hwndEditor, NULL, 0, 0, rect.right, rect.bottom, SWP_NOZORDER);
            }
            return 0;
        }
        
        case WM_SETFOCUS: {
            if (g_hwndEditor) {
                SetFocus(g_hwndEditor);
            }
            return 0;
        }
        
        case WM_COMMAND: {
            HandleMenuCommand(hwnd, LOWORD(wParam));
            return 0;
        }
        
        case WM_CLOSE: {
            // Check for unsaved changes
            if (g_hwndEditor) {
                EditorState *state = editor_get_state(g_hwndEditor);
                if (state && state->modified) {
                    int result = MessageBoxA(hwnd, 
                        "You have unsaved changes. Do you want to save before closing?",
                        "Unsaved Changes",
                        MB_YESNOCANCEL | MB_ICONQUESTION);
                    
                    if (result == IDCANCEL) {
                        return 0;  // Don't close
                    } else if (result == IDYES) {
                        SaveFile(hwnd, FALSE);
                    }
                }
            }
            DestroyWindow(hwnd);
            return 0;
        }
        
        case WM_DESTROY: {
            PostQuitMessage(0);
            return 0;
        }
    }
    
    return DefWindowProc(hwnd, msg, wParam, lParam);
}

// Handle menu commands
static void HandleMenuCommand(HWND hwnd, int id) {
    switch (id) {
        case ID_FILE_NEW: {
            EditorState *state = editor_get_state(g_hwndEditor);
            if (state && state->modified) {
                int result = MessageBoxA(hwnd,
                    "You have unsaved changes. Do you want to save before creating a new file?",
                    "Unsaved Changes",
                    MB_YESNOCANCEL | MB_ICONQUESTION);
                
                if (result == IDCANCEL) return;
                if (result == IDYES) SaveFile(hwnd, FALSE);
            }
            
            editor_new_file(g_hwndEditor);
            editor_update_title(hwnd, editor_get_state(g_hwndEditor));
            break;
        }
        
        case ID_FILE_OPEN: {
            EditorState *state = editor_get_state(g_hwndEditor);
            if (state && state->modified) {
                int result = MessageBoxA(hwnd,
                    "You have unsaved changes. Do you want to save before opening another file?",
                    "Unsaved Changes",
                    MB_YESNOCANCEL | MB_ICONQUESTION);
                
                if (result == IDCANCEL) return;
                if (result == IDYES) SaveFile(hwnd, FALSE);
            }
            
            char filename[MAX_PATH];
            if (file_open_dialog(hwnd, filename, MAX_PATH)) {
                if (editor_open_file(g_hwndEditor, filename)) {
                    editor_update_title(hwnd, editor_get_state(g_hwndEditor));
                } else {
                    MessageBoxA(hwnd, "Failed to open file", "Error", MB_ICONERROR);
                }
            }
            break;
        }
        
        case ID_FILE_SAVE:
            SaveFile(hwnd, FALSE);
            break;
            
        case ID_FILE_SAVEAS:
            SaveFile(hwnd, TRUE);
            break;
            
        case ID_FILE_EXIT:
            SendMessage(hwnd, WM_CLOSE, 0, 0);
            break;
            
        case ID_EDIT_COPY:
            editor_copy(g_hwndEditor);
            break;
            
        case ID_EDIT_PASTE:
            editor_paste(g_hwndEditor);
            break;
            
        case ID_EDIT_CUT:
            editor_cut(g_hwndEditor);
            break;
            
        case ID_SEARCH_FIND:
            ShowSearchDialog(hwnd);
            break;
    }
}

// Save file
static void SaveFile(HWND hwnd, BOOL saveAs) {
    EditorState *state = editor_get_state(g_hwndEditor);
    if (!state) return;
    
    char filename[MAX_PATH];
    
    if (saveAs || !state->filename[0]) {
        strcpy(filename, state->filename);
        if (!file_save_dialog(hwnd, filename, MAX_PATH)) {
            return;
        }
    } else {
        strcpy(filename, state->filename);
    }
    
    if (editor_save_file(g_hwndEditor, filename)) {
        editor_update_title(hwnd, state);
    } else {
        MessageBoxA(hwnd, "Failed to save file", "Error", MB_ICONERROR);
    }
}

// Search dialog controls
#define IDC_SEARCH_EDIT  101
#define IDC_SEARCH_NEXT  102
#define IDC_SEARCH_PREV  103

// Show search dialog
static void ShowSearchDialog(HWND parent) {
    if (g_hwndSearchDlg && IsWindow(g_hwndSearchDlg)) {
        SetFocus(g_hwndSearchDlg);
        return;
    }
    
    // Create a simple search dialog
    g_hwndSearchDlg = CreateWindowExA(
        WS_EX_TOOLWINDOW,
        "STATIC",
        "",
        WS_POPUP | WS_CAPTION | WS_SYSMENU,
        0, 0, 350, 80,
        parent,
        NULL,
        g_hInstance,
        NULL
    );
    
    SetWindowTextA(g_hwndSearchDlg, "Find");
    
    // Create search edit box
    HWND hEdit = CreateWindowExA(
        WS_EX_CLIENTEDGE,
        "EDIT",
        "",
        WS_CHILD | WS_VISIBLE | ES_AUTOHSCROLL,
        10, 15, 200, 25,
        g_hwndSearchDlg,
        (HMENU)IDC_SEARCH_EDIT,
        g_hInstance,
        NULL
    );
    
    // Create Find button
    CreateWindowExA(
        0,
        "BUTTON",
        "Find Next",
        WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
        220, 15, 70, 25,
        g_hwndSearchDlg,
        (HMENU)IDC_SEARCH_NEXT,
        g_hInstance,
        NULL
    );
    
    // Create Find Prev button
    CreateWindowExA(
        0,
        "BUTTON",
        "Previous",
        WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
        220, 42, 70, 25,
        g_hwndSearchDlg,
        (HMENU)IDC_SEARCH_PREV,
        g_hInstance,
        NULL
    );
    
    // Subclass the search dialog for button clicks
    SetWindowLongPtr(g_hwndSearchDlg, GWLP_WNDPROC, (LONG_PTR)SearchDlgProc);
    
    // Position dialog near top of parent
    RECT parentRect;
    GetWindowRect(parent, &parentRect);
    SetWindowPos(g_hwndSearchDlg, HWND_TOP,
        parentRect.right - 370, parentRect.top + 50,
        350, 80, SWP_SHOWWINDOW);
    
    SetFocus(hEdit);
}

// Search dialog procedure
static INT_PTR CALLBACK SearchDlgProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    switch (msg) {
        case WM_COMMAND: {
            int id = LOWORD(wParam);
            
            if (id == IDC_SEARCH_NEXT) {
                char query[256];
                GetDlgItemTextA(hwnd, IDC_SEARCH_EDIT, query, sizeof(query));
                
                EditorState *state = editor_get_state(g_hwndEditor);
                if (state && state->search.query[0] && strcmp(state->search.query, query) == 0) {
                    editor_find_next(g_hwndEditor);
                } else {
                    editor_find(g_hwndEditor, query);
                }
                SetFocus(g_hwndEditor);
                return TRUE;
            }
            
            if (id == IDC_SEARCH_PREV) {
                char query[256];
                GetDlgItemTextA(hwnd, IDC_SEARCH_EDIT, query, sizeof(query));
                
                EditorState *state = editor_get_state(g_hwndEditor);
                if (state && state->search.query[0] && strcmp(state->search.query, query) == 0) {
                    editor_find_prev(g_hwndEditor);
                } else {
                    editor_find(g_hwndEditor, query);
                }
                SetFocus(g_hwndEditor);
                return TRUE;
            }
            break;
        }
        
        case WM_CLOSE:
            DestroyWindow(hwnd);
            g_hwndSearchDlg = NULL;
            return TRUE;
            
        case WM_DESTROY:
            g_hwndSearchDlg = NULL;
            return TRUE;
    }
    
    return DefWindowProc(hwnd, msg, wParam, lParam);
}

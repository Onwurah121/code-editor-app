#include "file_io.h"
#include <commdlg.h>
#include <string.h>

// File filter for the dialogs
static const char FILE_FILTER[] = 
    "All Files (*.*)\0*.*\0"
    "Go Files (*.go)\0*.go\0"
    "C/C++ Files (*.c;*.cpp;*.h)\0*.c;*.cpp;*.h\0"
    "Text Files (*.txt)\0*.txt\0"
    "\0";

bool file_open_dialog(HWND parent, char *filename, size_t filename_size) {
    OPENFILENAMEA ofn;
    ZeroMemory(&ofn, sizeof(ofn));
    
    filename[0] = '\0';
    
    ofn.lStructSize = sizeof(ofn);
    ofn.hwndOwner = parent;
    ofn.lpstrFile = filename;
    ofn.nMaxFile = (DWORD)filename_size;
    ofn.lpstrFilter = FILE_FILTER;
    ofn.nFilterIndex = 1;
    ofn.lpstrFileTitle = NULL;
    ofn.nMaxFileTitle = 0;
    ofn.lpstrInitialDir = NULL;
    ofn.Flags = OFN_PATHMUSTEXIST | OFN_FILEMUSTEXIST | OFN_NOCHANGEDIR;
    
    return GetOpenFileNameA(&ofn) != 0;
}

bool file_save_dialog(HWND parent, char *filename, size_t filename_size) {
    OPENFILENAMEA ofn;
    ZeroMemory(&ofn, sizeof(ofn));
    
    ofn.lStructSize = sizeof(ofn);
    ofn.hwndOwner = parent;
    ofn.lpstrFile = filename;
    ofn.nMaxFile = (DWORD)filename_size;
    ofn.lpstrFilter = FILE_FILTER;
    ofn.nFilterIndex = 1;
    ofn.lpstrFileTitle = NULL;
    ofn.nMaxFileTitle = 0;
    ofn.lpstrInitialDir = NULL;
    ofn.Flags = OFN_PATHMUSTEXIST | OFN_OVERWRITEPROMPT | OFN_NOCHANGEDIR;
    ofn.lpstrDefExt = "txt";
    
    return GetSaveFileNameA(&ofn) != 0;
}

const char* file_basename(const char *path) {
    const char *name = strrchr(path, '\\');
    if (!name) name = strrchr(path, '/');
    return name ? name + 1 : path;
}

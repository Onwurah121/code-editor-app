#ifndef FILE_IO_H
#define FILE_IO_H

#include <stdbool.h>
#include <windows.h>

// Maximum path length
#define MAX_PATH_LEN 260

// Open file dialog - returns true if user selected a file
// filename buffer should be at least MAX_PATH_LEN chars
bool file_open_dialog(HWND parent, char *filename, size_t filename_size);

// Save file dialog - returns true if user selected a file
bool file_save_dialog(HWND parent, char *filename, size_t filename_size);

// Get just the filename from a path
const char* file_basename(const char *path);

#endif // FILE_IO_H

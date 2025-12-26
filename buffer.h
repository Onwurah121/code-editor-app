#ifndef BUFFER_H
#define BUFFER_H

#include <stddef.h>
#include <stdbool.h>

// Gap buffer for efficient text editing
// Structure: [text before gap][   GAP   ][text after gap]
typedef struct {
    char *data;         // Buffer memory
    size_t size;        // Total allocated size
    size_t gap_start;   // Start of gap (cursor position in buffer)
    size_t gap_end;     // End of gap
} GapBuffer;

// Initialization and cleanup
GapBuffer* buffer_create(size_t initial_size);
void buffer_free(GapBuffer *buf);

// File operations
bool buffer_load_file(GapBuffer *buf, const char *filename);
bool buffer_save_file(GapBuffer *buf, const char *filename);

// Text manipulation
void buffer_insert_char(GapBuffer *buf, char c);
void buffer_insert_string(GapBuffer *buf, const char *str, size_t len);
void buffer_delete_char_before(GapBuffer *buf);  // Backspace
void buffer_delete_char_after(GapBuffer *buf);   // Delete key

// Gap/cursor movement
void buffer_move_gap_to(GapBuffer *buf, size_t pos);

// Content access
size_t buffer_length(GapBuffer *buf);
char buffer_char_at(GapBuffer *buf, size_t pos);
size_t buffer_line_count(GapBuffer *buf);
size_t buffer_line_start(GapBuffer *buf, size_t line);
size_t buffer_line_length(GapBuffer *buf, size_t line);
void buffer_get_line(GapBuffer *buf, size_t line, char *out, size_t max_len);
char* buffer_get_text(GapBuffer *buf, size_t *out_len);

// Position conversion
size_t buffer_pos_from_line_col(GapBuffer *buf, size_t line, size_t col);
void buffer_line_col_from_pos(GapBuffer *buf, size_t pos, size_t *line, size_t *col);

#endif // BUFFER_H

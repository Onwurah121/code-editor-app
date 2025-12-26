#ifndef CURSOR_H
#define CURSOR_H

#include "buffer.h"
#include <stddef.h>

typedef struct {
    size_t row;         // Line number (0-indexed)
    size_t col;         // Column position (0-indexed)
    size_t preferred_col; // Preferred column for vertical movement
} Cursor;

// Initialize cursor
void cursor_init(Cursor *cursor);

// Movement
void cursor_move_up(Cursor *cursor, GapBuffer *buf);
void cursor_move_down(Cursor *cursor, GapBuffer *buf);
void cursor_move_left(Cursor *cursor, GapBuffer *buf);
void cursor_move_right(Cursor *cursor, GapBuffer *buf);
void cursor_move_home(Cursor *cursor);
void cursor_move_end(Cursor *cursor, GapBuffer *buf);

// Position setting
void cursor_set_position(Cursor *cursor, size_t row, size_t col, GapBuffer *buf);
void cursor_clamp(Cursor *cursor, GapBuffer *buf);

// Get buffer position
size_t cursor_get_buffer_pos(Cursor *cursor, GapBuffer *buf);

// Sync gap buffer to cursor position
void cursor_sync_gap(Cursor *cursor, GapBuffer *buf);

#endif // CURSOR_H

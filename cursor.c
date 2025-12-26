#include "cursor.h"

void cursor_init(Cursor *cursor) {
    cursor->row = 0;
    cursor->col = 0;
    cursor->preferred_col = 0;
}

void cursor_move_up(Cursor *cursor, GapBuffer *buf) {
    if (cursor->row > 0) {
        cursor->row--;
        // Restore preferred column or clamp to line length
        size_t line_len = buffer_line_length(buf, cursor->row);
        cursor->col = (cursor->preferred_col < line_len) ? cursor->preferred_col : line_len;
    }
}

void cursor_move_down(Cursor *cursor, GapBuffer *buf) {
    size_t line_count = buffer_line_count(buf);
    if (cursor->row < line_count - 1) {
        cursor->row++;
        // Restore preferred column or clamp to line length
        size_t line_len = buffer_line_length(buf, cursor->row);
        cursor->col = (cursor->preferred_col < line_len) ? cursor->preferred_col : line_len;
    }
}

void cursor_move_left(Cursor *cursor, GapBuffer *buf) {
    if (cursor->col > 0) {
        cursor->col--;
    } else if (cursor->row > 0) {
        // Move to end of previous line
        cursor->row--;
        cursor->col = buffer_line_length(buf, cursor->row);
    }
    cursor->preferred_col = cursor->col;
}

void cursor_move_right(Cursor *cursor, GapBuffer *buf) {
    size_t line_len = buffer_line_length(buf, cursor->row);
    if (cursor->col < line_len) {
        cursor->col++;
    } else if (cursor->row < buffer_line_count(buf) - 1) {
        // Move to start of next line
        cursor->row++;
        cursor->col = 0;
    }
    cursor->preferred_col = cursor->col;
}

void cursor_move_home(Cursor *cursor) {
    cursor->col = 0;
    cursor->preferred_col = 0;
}

void cursor_move_end(Cursor *cursor, GapBuffer *buf) {
    cursor->col = buffer_line_length(buf, cursor->row);
    cursor->preferred_col = cursor->col;
}

void cursor_set_position(Cursor *cursor, size_t row, size_t col, GapBuffer *buf) {
    size_t line_count = buffer_line_count(buf);
    
    // Clamp row
    if (row >= line_count) {
        row = (line_count > 0) ? line_count - 1 : 0;
    }
    
    // Clamp col
    size_t line_len = buffer_line_length(buf, row);
    if (col > line_len) {
        col = line_len;
    }
    
    cursor->row = row;
    cursor->col = col;
    cursor->preferred_col = col;
}

void cursor_clamp(Cursor *cursor, GapBuffer *buf) {
    cursor_set_position(cursor, cursor->row, cursor->col, buf);
}

size_t cursor_get_buffer_pos(Cursor *cursor, GapBuffer *buf) {
    return buffer_pos_from_line_col(buf, cursor->row, cursor->col);
}

void cursor_sync_gap(Cursor *cursor, GapBuffer *buf) {
    size_t pos = cursor_get_buffer_pos(cursor, buf);
    buffer_move_gap_to(buf, pos);
}

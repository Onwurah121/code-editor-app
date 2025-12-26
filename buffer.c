#include "buffer.h"
#include <stdlib.h>
#include <string.h>
#include <stdio.h>

#define MIN_GAP_SIZE 64
#define MAX_FILE_SIZE (1024 * 1024)  // 1MB limit

// Create a new gap buffer
GapBuffer* buffer_create(size_t initial_size) {
    if (initial_size < MIN_GAP_SIZE) {
        initial_size = MIN_GAP_SIZE;
    }
    
    GapBuffer *buf = (GapBuffer*)malloc(sizeof(GapBuffer));
    if (!buf) return NULL;
    
    buf->data = (char*)malloc(initial_size);
    if (!buf->data) {
        free(buf);
        return NULL;
    }
    
    buf->size = initial_size;
    buf->gap_start = 0;
    buf->gap_end = initial_size;
    
    return buf;
}

// Free the gap buffer
void buffer_free(GapBuffer *buf) {
    if (buf) {
        free(buf->data);
        free(buf);
    }
}

// Ensure the gap is large enough
static bool buffer_ensure_gap(GapBuffer *buf, size_t needed) {
    size_t gap_size = buf->gap_end - buf->gap_start;
    if (gap_size >= needed) return true;
    
    // Calculate new size (double or add needed, whichever is larger)
    size_t text_len = buffer_length(buf);
    size_t new_size = buf->size * 2;
    if (new_size < text_len + needed + MIN_GAP_SIZE) {
        new_size = text_len + needed + MIN_GAP_SIZE;
    }
    
    // Allocate new buffer
    char *new_data = (char*)malloc(new_size);
    if (!new_data) return false;
    
    // Copy text before gap
    memcpy(new_data, buf->data, buf->gap_start);
    
    // Copy text after gap to new position
    size_t after_gap_len = buf->size - buf->gap_end;
    size_t new_gap_end = new_size - after_gap_len;
    memcpy(new_data + new_gap_end, buf->data + buf->gap_end, after_gap_len);
    
    // Update buffer
    free(buf->data);
    buf->data = new_data;
    buf->size = new_size;
    buf->gap_end = new_gap_end;
    
    return true;
}

// Load file into buffer
bool buffer_load_file(GapBuffer *buf, const char *filename) {
    FILE *file = fopen(filename, "rb");
    if (!file) return false;
    
    // Get file size
    fseek(file, 0, SEEK_END);
    long file_size = ftell(file);
    fseek(file, 0, SEEK_SET);
    
    // Check size limit
    if (file_size > MAX_FILE_SIZE) {
        fclose(file);
        return false;
    }
    
    // Ensure buffer is large enough
    if (!buffer_ensure_gap(buf, file_size + MIN_GAP_SIZE)) {
        fclose(file);
        return false;
    }
    
    // Clear buffer and read file
    buf->gap_start = 0;
    buf->gap_end = buf->size;
    
    size_t bytes_read = fread(buf->data, 1, file_size, file);
    fclose(file);
    
    if (bytes_read != (size_t)file_size) {
        return false;
    }
    
    // Move gap to end of text
    buf->gap_start = bytes_read;
    
    return true;
}

// Save buffer to file
bool buffer_save_file(GapBuffer *buf, const char *filename) {
    FILE *file = fopen(filename, "wb");
    if (!file) return false;
    
    // Write text before gap
    if (buf->gap_start > 0) {
        if (fwrite(buf->data, 1, buf->gap_start, file) != buf->gap_start) {
            fclose(file);
            return false;
        }
    }
    
    // Write text after gap
    size_t after_gap_len = buf->size - buf->gap_end;
    if (after_gap_len > 0) {
        if (fwrite(buf->data + buf->gap_end, 1, after_gap_len, file) != after_gap_len) {
            fclose(file);
            return false;
        }
    }
    
    fclose(file);
    return true;
}

// Insert a single character at gap position
void buffer_insert_char(GapBuffer *buf, char c) {
    if (!buffer_ensure_gap(buf, 1)) return;
    buf->data[buf->gap_start++] = c;
}

// Insert a string at gap position
void buffer_insert_string(GapBuffer *buf, const char *str, size_t len) {
    if (!buffer_ensure_gap(buf, len)) return;
    memcpy(buf->data + buf->gap_start, str, len);
    buf->gap_start += len;
}

// Delete character before gap (Backspace)
void buffer_delete_char_before(GapBuffer *buf) {
    if (buf->gap_start > 0) {
        buf->gap_start--;
    }
}

// Delete character after gap (Delete key)
void buffer_delete_char_after(GapBuffer *buf) {
    if (buf->gap_end < buf->size) {
        buf->gap_end++;
    }
}

// Move gap to specified position
void buffer_move_gap_to(GapBuffer *buf, size_t pos) {
    size_t text_len = buffer_length(buf);
    if (pos > text_len) pos = text_len;
    
    if (pos < buf->gap_start) {
        // Move gap left
        size_t move_len = buf->gap_start - pos;
        buf->gap_end -= move_len;
        memmove(buf->data + buf->gap_end, buf->data + pos, move_len);
        buf->gap_start = pos;
    } else if (pos > buf->gap_start) {
        // Move gap right
        size_t move_len = pos - buf->gap_start;
        memmove(buf->data + buf->gap_start, buf->data + buf->gap_end, move_len);
        buf->gap_start += move_len;
        buf->gap_end += move_len;
    }
}

// Get total text length (excluding gap)
size_t buffer_length(GapBuffer *buf) {
    return buf->size - (buf->gap_end - buf->gap_start);
}

// Get character at logical position
char buffer_char_at(GapBuffer *buf, size_t pos) {
    if (pos >= buffer_length(buf)) return '\0';
    
    if (pos < buf->gap_start) {
        return buf->data[pos];
    } else {
        return buf->data[buf->gap_end + (pos - buf->gap_start)];
    }
}

// Count number of lines
size_t buffer_line_count(GapBuffer *buf) {
    size_t count = 1;
    size_t len = buffer_length(buf);
    
    for (size_t i = 0; i < len; i++) {
        if (buffer_char_at(buf, i) == '\n') {
            count++;
        }
    }
    
    return count;
}

// Get start position of a line (0-indexed)
size_t buffer_line_start(GapBuffer *buf, size_t line) {
    if (line == 0) return 0;
    
    size_t current_line = 0;
    size_t len = buffer_length(buf);
    
    for (size_t i = 0; i < len; i++) {
        if (buffer_char_at(buf, i) == '\n') {
            current_line++;
            if (current_line == line) {
                return i + 1;
            }
        }
    }
    
    return len;
}

// Get length of a line (excluding newline)
size_t buffer_line_length(GapBuffer *buf, size_t line) {
    size_t start = buffer_line_start(buf, line);
    size_t len = buffer_length(buf);
    size_t line_len = 0;
    
    for (size_t i = start; i < len; i++) {
        char c = buffer_char_at(buf, i);
        if (c == '\n' || c == '\r') break;
        line_len++;
    }
    
    return line_len;
}

// Get line content
void buffer_get_line(GapBuffer *buf, size_t line, char *out, size_t max_len) {
    size_t start = buffer_line_start(buf, line);
    size_t len = buffer_length(buf);
    size_t i = 0;
    
    while (i < max_len - 1 && start + i < len) {
        char c = buffer_char_at(buf, start + i);
        if (c == '\n' || c == '\r') break;
        out[i++] = c;
    }
    out[i] = '\0';
}

// Get all text (caller must free)
char* buffer_get_text(GapBuffer *buf, size_t *out_len) {
    size_t len = buffer_length(buf);
    char *text = (char*)malloc(len + 1);
    if (!text) {
        if (out_len) *out_len = 0;
        return NULL;
    }
    
    for (size_t i = 0; i < len; i++) {
        text[i] = buffer_char_at(buf, i);
    }
    text[len] = '\0';
    
    if (out_len) *out_len = len;
    return text;
}

// Convert line/col to buffer position
size_t buffer_pos_from_line_col(GapBuffer *buf, size_t line, size_t col) {
    size_t start = buffer_line_start(buf, line);
    size_t line_len = buffer_line_length(buf, line);
    
    if (col > line_len) col = line_len;
    return start + col;
}

// Convert buffer position to line/col
void buffer_line_col_from_pos(GapBuffer *buf, size_t pos, size_t *line, size_t *col) {
    size_t len = buffer_length(buf);
    if (pos > len) pos = len;
    
    size_t current_line = 0;
    size_t line_start = 0;
    
    for (size_t i = 0; i < pos; i++) {
        if (buffer_char_at(buf, i) == '\n') {
            current_line++;
            line_start = i + 1;
        }
    }
    
    *line = current_line;
    *col = pos - line_start;
}

#include "search.h"
#include <string.h>
#include <ctype.h>

void search_init(SearchState *state) {
    state->query[0] = '\0';
    state->match_count = 0;
    state->current_match = -1;
    state->case_sensitive = false;
}

// Case-insensitive strstr
static char* stristr(const char *haystack, const char *needle) {
    if (!*needle) return (char*)haystack;
    
    for (; *haystack; haystack++) {
        const char *h = haystack;
        const char *n = needle;
        
        while (*h && *n && tolower((unsigned char)*h) == tolower((unsigned char)*n)) {
            h++;
            n++;
        }
        
        if (!*n) return (char*)haystack;
    }
    
    return NULL;
}

int search_find(SearchState *state, GapBuffer *buf, const char *query) {
    // Clear previous results
    state->match_count = 0;
    state->current_match = -1;
    
    if (!query || !query[0]) {
        state->query[0] = '\0';
        return 0;
    }
    
    // Store query
    strncpy(state->query, query, sizeof(state->query) - 1);
    state->query[sizeof(state->query) - 1] = '\0';
    
    size_t query_len = strlen(query);
    size_t line_count = buffer_line_count(buf);
    
    // Search each line
    char line_buf[4096];
    for (size_t row = 0; row < line_count && state->match_count < MAX_SEARCH_MATCHES; row++) {
        buffer_get_line(buf, row, line_buf, sizeof(line_buf));
        
        const char *line_ptr = line_buf;
        const char *found;
        
        while ((found = (state->case_sensitive ? strstr(line_ptr, query) : stristr(line_ptr, query))) != NULL) {
            if (state->match_count >= MAX_SEARCH_MATCHES) break;
            
            SearchMatch *match = &state->matches[state->match_count++];
            match->row = row;
            match->col = found - line_buf;
            match->length = query_len;
            
            line_ptr = found + 1;  // Continue searching after this match
        }
    }
    
    // Select first match
    if (state->match_count > 0) {
        state->current_match = 0;
    }
    
    return state->match_count;
}

bool search_next(SearchState *state) {
    if (state->match_count == 0) return false;
    
    state->current_match++;
    if (state->current_match >= state->match_count) {
        state->current_match = 0;  // Wrap around
    }
    
    return true;
}

bool search_prev(SearchState *state) {
    if (state->match_count == 0) return false;
    
    state->current_match--;
    if (state->current_match < 0) {
        state->current_match = state->match_count - 1;  // Wrap around
    }
    
    return true;
}

SearchMatch* search_get_current(SearchState *state) {
    if (state->current_match < 0 || state->current_match >= state->match_count) {
        return NULL;
    }
    return &state->matches[state->current_match];
}

bool search_is_match_at(SearchState *state, size_t row, size_t col) {
    for (int i = 0; i < state->match_count; i++) {
        SearchMatch *m = &state->matches[i];
        if (m->row == row && col >= m->col && col < m->col + m->length) {
            return true;
        }
    }
    return false;
}

void search_clear(SearchState *state) {
    search_init(state);
}

#ifndef SEARCH_H
#define SEARCH_H

#include "buffer.h"
#include <stdbool.h>

// Maximum number of search matches to store
#define MAX_SEARCH_MATCHES 1000

// A search match
typedef struct {
    size_t row;
    size_t col;
    size_t length;
} SearchMatch;

// Search state
typedef struct {
    char query[256];
    SearchMatch matches[MAX_SEARCH_MATCHES];
    int match_count;
    int current_match;  // Index of currently selected match (-1 if none)
    bool case_sensitive;
} SearchState;

// Initialize search state
void search_init(SearchState *state);

// Perform search
int search_find(SearchState *state, GapBuffer *buf, const char *query);

// Navigate matches
bool search_next(SearchState *state);
bool search_prev(SearchState *state);

// Get current match
SearchMatch* search_get_current(SearchState *state);

// Check if position is within a match
bool search_is_match_at(SearchState *state, size_t row, size_t col);

// Clear search
void search_clear(SearchState *state);

#endif // SEARCH_H

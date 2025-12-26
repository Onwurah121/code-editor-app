#ifndef LEXER_H
#define LEXER_H

#include <stddef.h>
#include <windows.h>

// Token types for syntax highlighting
// Using ETOKEN prefix to avoid conflicts with Windows TOKEN_TYPE
typedef enum {
    ETOKEN_NORMAL,
    ETOKEN_KEYWORD,    // func, if, for, return, etc.
    ETOKEN_BUILTIN,    // int, string, bool, etc.
    ETOKEN_STRING,     // "..." or `...`
    ETOKEN_COMMENT,    // // or /* */
    ETOKEN_NUMBER,     // integers, floats
    ETOKEN_OPERATOR,   // +, -, =, etc.
    ETOKEN_PUNCTUATION // {, }, (, ), etc.
} EditorTokenType;

// A styled segment of text
typedef struct {
    int start;        // Start position in line
    int end;          // End position in line
    EditorTokenType type;
} EditorToken;

// Maximum tokens per line
#define MAX_TOKENS_PER_LINE 256

// Get color for token type
COLORREF lexer_get_color(EditorTokenType type);

// Tokenize a line of Go code
// Returns number of tokens found
int lexer_tokenize_line(const char *line, EditorToken *tokens, int max_tokens);

// Detect language from filename
const char* lexer_detect_language(const char *filename);

#endif // LEXER_H

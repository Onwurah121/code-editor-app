#include "lexer.h"
#include <string.h>
#include <ctype.h>

// Go keywords
static const char *go_keywords[] = {
    "break", "case", "chan", "const", "continue", "default", "defer",
    "else", "fallthrough", "for", "func", "go", "goto", "if", "import",
    "interface", "map", "package", "range", "return", "select", "struct",
    "switch", "type", "var", NULL
};

// Go built-in types
static const char *go_types[] = {
    "bool", "byte", "complex64", "complex128", "error", "float32", "float64",
    "int", "int8", "int16", "int32", "int64", "rune", "string",
    "uint", "uint8", "uint16", "uint32", "uint64", "uintptr",
    "true", "false", "nil", "iota", NULL
};

// Color scheme (dark theme)
COLORREF lexer_get_color(EditorTokenType type) {
    switch (type) {
        case ETOKEN_KEYWORD:     return RGB(197, 134, 192);  // Purple
        case ETOKEN_BUILTIN:     return RGB(78, 201, 176);   // Teal
        case ETOKEN_STRING:      return RGB(206, 145, 120);  // Orange
        case ETOKEN_COMMENT:     return RGB(106, 153, 85);   // Green
        case ETOKEN_NUMBER:      return RGB(181, 206, 168);  // Light green
        case ETOKEN_OPERATOR:    return RGB(212, 212, 212);  // Light gray
        case ETOKEN_PUNCTUATION: return RGB(212, 212, 212);  // Light gray
        default:                 return RGB(212, 212, 212);  // Default white
    }
}

// Check if string matches a keyword
static int is_keyword(const char *word, size_t len) {
    for (int i = 0; go_keywords[i] != NULL; i++) {
        if (strlen(go_keywords[i]) == len && strncmp(word, go_keywords[i], len) == 0) {
            return 1;
        }
    }
    return 0;
}

// Check if string matches a type
static int is_builtin_type(const char *word, size_t len) {
    for (int i = 0; go_types[i] != NULL; i++) {
        if (strlen(go_types[i]) == len && strncmp(word, go_types[i], len) == 0) {
            return 1;
        }
    }
    return 0;
}

// Check if character is an operator
static int is_operator(char c) {
    return strchr("+-*/%=<>!&|^~", c) != NULL;
}

// Check if character is punctuation
static int is_punctuation(char c) {
    return strchr("{}[]();:,.", c) != NULL;
}

// Tokenize a line of Go code
int lexer_tokenize_line(const char *line, EditorToken *tokens, int max_tokens) {
    int token_count = 0;
    int i = 0;
    int len = (int)strlen(line);
    
    while (i < len && token_count < max_tokens) {
        // Skip whitespace
        if (isspace((unsigned char)line[i])) {
            i++;
            continue;
        }
        
        EditorToken tok = {0};
        tok.start = i;
        
        // Check for line comment
        if (i + 1 < len && line[i] == '/' && line[i + 1] == '/') {
            tok.type = ETOKEN_COMMENT;
            tok.end = len;
            tokens[token_count++] = tok;
            break;  // Rest of line is comment
        }
        
        // Check for string literal (double quote)
        if (line[i] == '"') {
            tok.type = ETOKEN_STRING;
            i++;
            while (i < len && line[i] != '"') {
                if (line[i] == '\\' && i + 1 < len) i++;  // Skip escape
                i++;
            }
            if (i < len) i++;  // Skip closing quote
            tok.end = i;
            tokens[token_count++] = tok;
            continue;
        }
        
        // Check for raw string literal (backtick)
        if (line[i] == '`') {
            tok.type = ETOKEN_STRING;
            i++;
            while (i < len && line[i] != '`') i++;
            if (i < len) i++;  // Skip closing backtick
            tok.end = i;
            tokens[token_count++] = tok;
            continue;
        }
        
        // Check for character literal
        if (line[i] == '\'') {
            tok.type = ETOKEN_STRING;
            i++;
            while (i < len && line[i] != '\'') {
                if (line[i] == '\\' && i + 1 < len) i++;
                i++;
            }
            if (i < len) i++;
            tok.end = i;
            tokens[token_count++] = tok;
            continue;
        }
        
        // Check for number
        if (isdigit((unsigned char)line[i]) || 
            (line[i] == '.' && i + 1 < len && isdigit((unsigned char)line[i + 1]))) {
            tok.type = ETOKEN_NUMBER;
            // Handle hex (0x), octal (0o), binary (0b)
            if (line[i] == '0' && i + 1 < len) {
                char next = tolower((unsigned char)line[i + 1]);
                if (next == 'x' || next == 'o' || next == 'b') {
                    i += 2;
                }
            }
            while (i < len && (isalnum((unsigned char)line[i]) || line[i] == '.' || line[i] == '_')) {
                i++;
            }
            tok.end = i;
            tokens[token_count++] = tok;
            continue;
        }
        
        // Check for identifier or keyword
        if (isalpha((unsigned char)line[i]) || line[i] == '_') {
            int start = i;
            while (i < len && (isalnum((unsigned char)line[i]) || line[i] == '_')) {
                i++;
            }
            size_t word_len = i - start;
            
            if (is_keyword(line + start, word_len)) {
                tok.type = ETOKEN_KEYWORD;
            } else if (is_builtin_type(line + start, word_len)) {
                tok.type = ETOKEN_BUILTIN;
            } else {
                tok.type = ETOKEN_NORMAL;
            }
            tok.end = i;
            tokens[token_count++] = tok;
            continue;
        }
        
        // Check for operator
        if (is_operator(line[i])) {
            tok.type = ETOKEN_OPERATOR;
            // Handle multi-char operators
            while (i < len && is_operator(line[i])) i++;
            tok.end = i;
            tokens[token_count++] = tok;
            continue;
        }
        
        // Check for punctuation
        if (is_punctuation(line[i])) {
            tok.type = ETOKEN_PUNCTUATION;
            tok.end = i + 1;
            tokens[token_count++] = tok;
            i++;
            continue;
        }
        
        // Unknown character, treat as normal
        tok.type = ETOKEN_NORMAL;
        tok.end = i + 1;
        tokens[token_count++] = tok;
        i++;
    }
    
    return token_count;
}

// Detect language from filename
const char* lexer_detect_language(const char *filename) {
    if (!filename) return "text";
    
    const char *ext = strrchr(filename, '.');
    if (!ext) return "text";
    
    if (strcmp(ext, ".go") == 0) return "go";
    if (strcmp(ext, ".c") == 0 || strcmp(ext, ".h") == 0) return "c";
    if (strcmp(ext, ".cpp") == 0 || strcmp(ext, ".hpp") == 0) return "cpp";
    if (strcmp(ext, ".py") == 0) return "python";
    if (strcmp(ext, ".js") == 0) return "javascript";
    
    return "text";
}

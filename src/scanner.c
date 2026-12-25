#include "tree_sitter/alloc.h"
#include "tree_sitter/parser.h"

enum TokenType { FAKE_EOL, SUBSTITUTION_START, INDEX_START, KEY_DOLLAR };

// Openers passed while looking for a closer before giving up, which keeps a line full of them from being quadratic. ~keep
#define MAX_OPEN 50

// Per parser, never global: parsers on other threads run this scanner at the same time. ~keep
typedef struct {
    bool reached_eof;
} Scanner;

static bool is_line_end(const TSLexer *lexer) {
    return lexer->eof(lexer) || lexer->lookahead == '\n' || lexer->lookahead == '\r';
}

// A "${" is a substitution when something non-empty and a matching "}" follow it on the logical line.
static bool scan_substitution(TSLexer *lexer) {
    lexer->advance(lexer, false);
    if (lexer->lookahead != '{') {
        return false;
    }
    lexer->advance(lexer, false);
    lexer->mark_end(lexer);
    if (lexer->lookahead == '}') {
        return false;
    }
    unsigned depth = 1;
    while (!is_line_end(lexer)) {
        int32_t c = lexer->lookahead;
        lexer->advance(lexer, false);
        if (c == '\\') {
            bool carriage_return = lexer->lookahead == '\r';
            lexer->advance(lexer, false);
            if (carriage_return && lexer->lookahead == '\n') {
                lexer->advance(lexer, false);
            }
        } else if (c == '$' && lexer->lookahead == '{') {
            lexer->advance(lexer, false);
            if (++depth > MAX_OPEN) {
                return false;
            }
        } else if (c == '}' && --depth == 0) {
            return true;
        }
    }
    return false;
}

static bool ends_key(int32_t c) { return c == ' ' || c == '\t' || c == '\f' || c == '=' || c == ':'; }

// A "[" opens an index when a "]" follows it on the same line, before anything that would end the key.
static bool scan_index(TSLexer *lexer) {
    lexer->advance(lexer, false);
    lexer->mark_end(lexer);
    unsigned open = 1;
    while (!is_line_end(lexer) && !ends_key(lexer->lookahead)) {
        if (lexer->lookahead == ']') {
            return true;
        }
        if (lexer->lookahead == '[' && ++open > MAX_OPEN) {
            return false;
        }
        if (lexer->lookahead == '\\') {
            lexer->advance(lexer, false);
            if (is_line_end(lexer)) {
                return false;
            }
        }
        lexer->advance(lexer, false);
    }
    return false;
}

void *tree_sitter_properties_external_scanner_create(void) { return ts_calloc(1, sizeof(Scanner)); }

void tree_sitter_properties_external_scanner_destroy(void *payload) { ts_free(payload); }

bool tree_sitter_properties_external_scanner_scan(void *payload, TSLexer *lexer, const bool *valid_symbols) {
    Scanner *scanner = payload;

    // The end of file ends the last line exactly once, so a second request at the same position must fail. ~keep
    if (lexer->eof(lexer)) {
        lexer->result_symbol = FAKE_EOL;
        scanner->reached_eof = !scanner->reached_eof && valid_symbols[FAKE_EOL];
        return scanner->reached_eof;
    }
    scanner->reached_eof = false;

    if (lexer->lookahead == '$' && valid_symbols[KEY_DOLLAR]) {
        lexer->advance(lexer, false);
        lexer->result_symbol = KEY_DOLLAR;
        return true;
    }
    if (lexer->lookahead == '$' && valid_symbols[SUBSTITUTION_START]) {
        lexer->result_symbol = SUBSTITUTION_START;
        return scan_substitution(lexer);
    }
    if (lexer->lookahead == '[' && valid_symbols[INDEX_START]) {
        lexer->result_symbol = INDEX_START;
        return scan_index(lexer);
    }
    return false;
}

unsigned tree_sitter_properties_external_scanner_serialize(void *payload, char *buffer) {
    Scanner *scanner = payload;
    buffer[0] = (char)scanner->reached_eof;
    return 1;
}

void tree_sitter_properties_external_scanner_deserialize(void *payload, const char *buffer, unsigned length) {
    Scanner *scanner = payload;
    scanner->reached_eof = length > 0 && buffer[0] != 0;
}

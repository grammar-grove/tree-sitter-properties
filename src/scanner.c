#include "tree_sitter/alloc.h"
#include "tree_sitter/parser.h"

enum TokenType { FAKE_EOL };

// Per parser, never global: parsers on other threads run this scanner at the same time. ~keep
typedef struct {
    bool reached_eof;
} Scanner;

void *tree_sitter_properties_external_scanner_create(void) { return ts_calloc(1, sizeof(Scanner)); }

void tree_sitter_properties_external_scanner_destroy(void *payload) { ts_free(payload); }

// The end of file ends the last line exactly once, so a second request at the same position must fail. ~keep
bool tree_sitter_properties_external_scanner_scan(void *payload, TSLexer *lexer, const bool *valid_symbols) {
    Scanner *scanner = payload;
    lexer->result_symbol = FAKE_EOL;
    scanner->reached_eof = !scanner->reached_eof && valid_symbols[FAKE_EOL] && lexer->eof(lexer);
    return scanner->reached_eof;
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

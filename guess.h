#include "database.h"

typedef enum {
    GUESS_OK,
    GUESS_DB_ERROR,
    GUESS_TREE_ERROR,
    GUESS_TREE_STRUCT_ERROR,
    GUESS_IO_ERROR,
    GUESS_UPDATE_DB,
} GuessError;

// TODO: move utils to utils.h
void print_tag(size_t n);
GuessError clear_input();
GuessError read_string(char** string_ptr);
GuessError guess_start(Database* db);

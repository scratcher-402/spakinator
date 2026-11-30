#include "database.h"
#include "guess.h"
#include "spdebug.h"
#include "definition.h"

// TODO: compare + definition
// TODO*: озвучка через espeak
// TODO*: GUI

// TODO: better messages
// TODO*: run dot from program, more beautiful
int main(int argc, const char** argv) {
    if (argc != 2) {
        fprintf(stderr, "Usage: %s path/to/db.txt\n", (argc != 0) ? argv[0] : "akinator");
        return 1;
    }

    const char* db_path = argv[1];
    Database db = {};
    DBError db_err = db_load(db_path, &db);
    if (db_err) {
        $fatal("Could not load database '%s'", db_path);
        return 1;
    }

    int ret = 0;

    while (1) {
        int choice = 0;
        printf(
            "Select action: \n"
            " 1) Start guessing\n"
            " 2) Dump database to dot file\n"
            " 3) Get definition\n"
            " 0) Quit\n"
            "> "
        );
        int count = scanf(" %d", &choice);
        if (count != 1) {
            $errno;
            $fatal("Input error");
            ret = 1;
            goto cleanup;
        }
        clear_input();

        switch (choice) {
            case 1: {
                GuessError guess_err = guess_start(&db);
                if (guess_err == GUESS_UPDATE_DB) {
                    db_err = db_save(&db);
                    if (db_err) {
                        $fatal("Error while saving database");
                        ret = 1;
                        goto cleanup;
                    }

                    $info("Database saved");
                } else if (guess_err) {
                    $fatal("Error while guessing");
                    ret = 1;
                    goto cleanup;
                }

                break;
            }

            case 2:
                {
                    TreeError tree_err = tree_dot_dump(db.root);
                    if (tree_err) {
                        $err("Could not dump tree to dot file");
                    } else {
                        $info("Dot dump saved to tree_sump.dot");
                    }
                }

                break;

            case 3:
                {
                    char* text = NULL;

                    printf("Please enter object name.\n> ");
                    GuessError guess_err = read_string(&text);
                    if (guess_err) {
                        $err("Error while reading user input, code %d", (int)guess_err);
                        break;
                    }

                    print_definition(db.root, text);
                    free(text);
                }

                break;

            case 0:
                goto cleanup;

            default:
                $err("Unknown choice: '%d'", choice);
                break;
        }
    }

cleanup:
    db_close(&db);
    return ret;
}

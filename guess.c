#include <assert.h>
#include <stdio.h>

#include "guess.h"
#include "database.h"
#include "lib/sptree/sptree.h"
#include "spdebug.h"
#include "tree.h"

void print_tag(size_t depth) {
    for (size_t _ = 0; _ < depth + 1; _++) putchar('>');
    putchar(' ');
}

typedef enum {
    YN_NO_DEFAULT = 0,
    YN_DEFAULT_N = 1,
    YN_DEFAULT_Y = 2,
} YesNoDefault;

GuessError clear_input() {
    int c = 0;
    do {
        c = getchar();
    } while (c != '\n' && c != EOF); // clear input

    if (c == EOF) {
        $err("[read_yes_no] Error while reading user input");
        return GUESS_IO_ERROR;
    }

    return GUESS_OK;
}

static GuessError read_yes_no(YesNoDefault def, bool* ans) {
    char choice = 0;

    do {
        int count = scanf("%c", &choice);
        if (count != 1) {
            $errno;
            $err("[read_yes_no] Error while reading user input");
            return GUESS_IO_ERROR;
        }

        if (choice != '\n') {
            GuessError err = clear_input();
            if (err) return err;
        }
    } while (def == YN_NO_DEFAULT && choice == '\n');

    if (choice == 'y' || choice == 'Y') {
        *ans = true;
        return GUESS_OK;
    } else if (choice == 'n' || choice == 'N') {
        *ans = false;
        return GUESS_OK;
    } else {
        if (def == YN_NO_DEFAULT) {
            puts("Please enter Y or N.");
            return read_yes_no(def, ans);
        } else {
            *ans = (bool)(def - 1);
            return GUESS_OK;
        }
    }
}

GuessError read_string(char** string_ptr) {
    char* text = NULL;
    size_t n = 0;
    ssize_t result = getline(&text, &n, stdin);
    if (result == -1) {
        $errno;
        $err("[read_string] Error while reading user input");
        free(text);
        return GUESS_IO_ERROR;
    }

    char* pos = strchr(text, '\n');
    if (pos != NULL) *pos = '\0';

    *string_ptr = text;

    return GUESS_OK;
}

static int create_new_item_from_input(TreeNode** node) {
    char* text = NULL;
    GuessError guess_err = read_string(&text);
    if (guess_err) return guess_err;

    NodeItem item = {
        .text = text,
    };

    TreeError tree_err = tree_new_node(node, &item);
    if (tree_err) {
        $err("[add_item] Could not create new node");
        return GUESS_TREE_ERROR;
    }

    return 0;
}

static int nonexistent_item(TreeNode* node, TreeAttachMode mode) {
    printf("There is no elements matching these criteria. Would you like to add one? [y/N] ");

    bool choice = false;
    GuessError guess_err = read_yes_no(YN_DEFAULT_N, &choice);
    if (guess_err) return guess_err;

    int err = 0;
    TreeNode* new_node = NULL;
    TreeError tree_err = TREE_OK;

    if (choice) {
        printf("What is it? > \n"
                "Please enter a name of an object matching this definition.\n"
                "> ");
        err = create_new_item_from_input(&new_node);
        if (err) return err;

        tree_err = tree_attach(node, new_node, mode);
        if (tree_err) {
            $err("[nonexistent_item] Error while attaching new node");
            tree_free(&new_node);
            return GUESS_TREE_ERROR;
        }

        return GUESS_UPDATE_DB;
    }

    return 0;
}

static int handle_leaf(TreeNode* node) {
    printf("Is it %s? [Y/n] ", node->el.text);

    bool choice = false;
    GuessError guess_err = read_yes_no(YN_DEFAULT_Y, &choice);
    if (guess_err) return guess_err;

    if (!choice) {
        TreeNode* old_variant = NULL;
        TreeNode* new_variant = NULL;

        printf("What is it?\n"
                "Please enter a name of another object matching this definition.\n"
                "> ");
        int err = create_new_item_from_input(&new_variant);
        if (err) return err;

        printf("What makes %s different from %s?\n"
                "Enter a yes/no question with a question mark, for example: 'Is it a movie character?'"
                "> ", new_variant->el.text, node->el.text);
        err = create_new_item_from_input(&old_variant);
        if (err) return err;

        char* question = old_variant->el.text;
        old_variant->el.text = node->el.text;
        node->el.text = question;

        printf("Is this statement true for %s? (otherwise it is true for %s) [Y/n] ", new_variant->el.text, old_variant->el.text);
        guess_err = read_yes_no(YN_DEFAULT_Y, &choice);
        if (guess_err) return guess_err;

        if (choice) {
            tree_attach(node, new_variant, TREE_ATTACH_RIGHT);
            tree_attach(node, old_variant, TREE_ATTACH_LEFT);
        } else {
            tree_attach(node, new_variant, TREE_ATTACH_LEFT);
            tree_attach(node, old_variant, TREE_ATTACH_RIGHT);
        }

        return GUESS_UPDATE_DB;
    }

    return GUESS_OK;
}

int guess_handler(TreeNode* node, TreeWalkDirection* direction, TreeNodeType type, size_t depth) {
    if (node == NULL) {
        $err("[guess_handler] Got empty item. Tree structure may be invalid");
        return GUESS_TREE_STRUCT_ERROR;
    }

    print_tag(depth);

    if (tree_is_leaf(node)) {
        int err = handle_leaf(node);
        *direction = TWD_QUIT;
        return err;
    } else {
        printf("%s [y/n] ", node->el.text);

        bool choice = false;
        GuessError guess_err = read_yes_no(YN_NO_DEFAULT, &choice);
        if (guess_err) return guess_err;

        TreeError err;

        if (choice) {
            if (type & TNT_RIGHT) {
                *direction = TWD_RIGHT;
                return 0;
            } else {
                err = nonexistent_item(node, TREE_ATTACH_RIGHT);
                *direction = TWD_QUIT;
                return err;
            }
        } else {
            if (type & TNT_LEFT) {
                *direction = TWD_LEFT;
                return 0;
            } else {
                err = nonexistent_item(node, TREE_ATTACH_LEFT);
                *direction = TWD_QUIT;
                return err;
            }
        }
    }
}

GuessError guess_start(Database* db) {
    assert(db != NULL);

    DBError err = DB_OK;

    TreeNode* root;
    err = db_get_root(db, &root);
    if (err) {
        $err("[guess_start] Could not get root node");
        return GUESS_DB_ERROR;
    }

    return (GuessError)tree_custom_walk(root, guess_handler);
}

#include "definition.h"
#include "guess.h"

static const size_t initial_stack_size = 16;
static const size_t max_stack_size = 1048576;

typedef struct {
    const char* def;
    TreeNode** result_node;
} FindObjectContext;

// TODO: return codes ldfjgskdrdhgksehzgkjehsrljsfewlshafksjhv

static int find_object_handler(TreeNode* node, TreeWalkStatus status, size_t _, void* arg) {
    if (status == TWS_PRE && tree_is_leaf(node)) {
        FindObjectContext* ctx = (FindObjectContext*)arg;
        if (strcmp(node->el.text, ctx->def) == 0) {
            *(ctx->result_node) = node;
        }
    }

    return 0;
}

int find_object(TreeNode* root, const char* def, TreeNode** result_node) {
    assert(root != NULL);
    assert(def != NULL);
    assert(result_node != NULL);

    FindObjectContext ctx = {
        .def = def,
        .result_node = result_node,
    };

    int err = tree_walk_r(root, find_object_handler, (void*)&ctx);
    if (err) return err;

    return 0;
}

int save_path_to_object(TreeNode* node, Stack* stk) {
    assert(node != NULL);
    assert(stk != NULL);

    TreeError tree_err = TREE_OK;
    int stack_err = STACK_OK;
    while (1) {
        stack_err = stack_push(stk, node);
        if (stack_err) {
            $err("[save_path_to_object] Error in stack, code %d", stack_err);
            return 1;
        }

        tree_err = tree_get_parent(node, &node);
        if (tree_err == TREE_ERR_WALK) break;
        else if (tree_err) {
            $err("[save_path_to_object] Error in tree, code %d", (int)tree_err);
            return 2;
        }
    }

    return 0;
}

static void print_definition_item(TreeNode* node, TreeNode* next, size_t depth) {
    print_tag(depth);
    printf("%s ", node->el.text);

    if (next) {
        if (node->left == next) printf("NO");
        if (node->right == next) printf("YES");
    }

    putchar('\n');
}

int print_definition(TreeNode* root, const char* def) {
    assert(root != NULL);
    assert(def != NULL);
    int ret = 0;

    TreeNode* node = NULL;
    int err = find_object(root, def, &node);
    if (err) return err;

    if (node == NULL) {
        $err("[print_definition] object not found");
        return 3;
    }

    Stack* stk;
    err = stack_new(&stk, initial_stack_size, max_stack_size);
    if (err) return err;

    err = save_path_to_object(node, stk);
    if (err) {
        ret = err;
        goto cleanup;
    }

    TreeNode* prev = NULL;
    size_t depth = 0;
    err = stack_pop(stk, &prev);
    if (err) {
        ret = err;
        goto cleanup;
    }
    printf("  --- Definition of '%s' ---\n", def);
    while (!stack_empty(stk)) {
        err = stack_pop(stk, &node);
        if (err) return err;

        print_definition_item(prev, node, depth);
        prev = node;
        depth++;
    }
    printf("  --- End of definition ---\n");

cleanup:
    stack_free(&stk);
    return ret;
}

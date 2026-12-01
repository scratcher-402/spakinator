#include "definition.h"
#include "guess.h"

static const size_t initial_stack_size = 16;
static const size_t max_stack_size = 1048576;

typedef struct {
    const char* def;
    TreeNode** result_node;
} FindObjectContext;

static int find_object_handler(TreeNode* node, TreeWalkStatus status, size_t _, void* arg) {
    if (status == TWS_PRE && tree_is_leaf(node)) {
        FindObjectContext* ctx = (FindObjectContext*)arg;
        if (strcmp(node->el.text, ctx->def) == 0) {
            *(ctx->result_node) = node;
        }
    }

    return 0;
}

DefError find_object(TreeNode* root, const char* def, TreeNode** result_node) {
    assert(root != NULL);
    assert(def != NULL);
    assert(result_node != NULL);

    *result_node = NULL;

    FindObjectContext ctx = {
        .def = def,
        .result_node = result_node,
    };

    TreeError err = tree_walk_r(root, find_object_handler, (void*)&ctx);
    if (err) {
        $err("[find_object] Error while walking through the tree");
        return DEF_TREE_ERR;
    }

    if (*result_node == NULL) return DEF_ERR_NOT_FOUND;

    return 0;
}

DefError save_object_path(TreeNode* node, Stack* stk) {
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

DefError print_definition(TreeNode* root, const char* def) {
    assert(root != NULL);
    assert(def != NULL);
    DefError ret = 0;

    TreeNode* node = NULL;
    DefError err = find_object(root, def, &node);
    if (err == DEF_ERR_NOT_FOUND) {
        $err("[print_definition] object not found");
        return 3;
    } else if (err) return err;

    Stack* stk = NULL;
    int stack_err = stack_new(&stk, initial_stack_size, max_stack_size);
    if (stack_err) {
        $err("[print_definition] Could not create stack for object definition");
        return DEF_STACK_ERR;
    }

    err = save_object_path(node, stk);
    if (err) {
        ret = err;
        goto cleanup;
    }

    TreeNode* prev = NULL;
    size_t depth = 0;
    stack_err = stack_pop(stk, &prev);
    if (stack_err) {
        ret = DEF_STACK_ERR;
        $err("[print_definition] Error in stack while reading definition");
        goto cleanup;
    }
    printf("  --- Definition of '%s' ---\n", def);
    while (!stack_empty(stk)) {
        stack_err = stack_pop(stk, &node);
        if (stack_err) {
            ret = DEF_STACK_ERR;
            $err("[print_definition] Error in stack while reading definition");
            goto cleanup;
        }

        print_definition_item(prev, node, depth);
        prev = node;
        depth++;
    }
    if (depth == 0) printf("      (empty definition)\n");
    printf("  --- End of definition ---\n");

cleanup:
    stack_free(&stk);
    return ret;
}

// TODO: split into functions
DefError compare_objects(TreeNode* root, const char* obj1, const char* obj2) {
    assert(root != NULL);
    assert(obj1 != NULL);
    assert(obj2 != NULL);
    DefError ret = DEF_OK;

    TreeNode* node1 = NULL;
    TreeNode* node2 = NULL;

    DefError err = find_object(root, obj1, &node1);
    if (err == DEF_ERR_NOT_FOUND) {
        $err("[compare_objects] first object not found");
        return 3;
    } else if (err) return err;

    err = find_object(root, obj2, &node2);
    if (err == DEF_ERR_NOT_FOUND) {
        $err("[compare_objects] second object not found");
        return 3;
    } else if (err) return err;

    Stack* stk1 = NULL;
    Stack* stk2 = NULL;

    int stack_err = stack_new(&stk1, initial_stack_size, max_stack_size);
    if (stack_err) {
        $err("[compare_objects] Could not create stack for first object definition");
        return DEF_STACK_ERR;
    }
    stack_err = stack_new(&stk2, initial_stack_size, max_stack_size);
    if (stack_err) {
        $err("[compare_objects] Could not create stack for second object definition");
        return DEF_STACK_ERR;
    }

    err = save_object_path(node1, stk1);
    if (err) {
        $err("[compare_objects] Could not recover path to first object");
        ret = err;
        goto cleanup;
    }
    err = save_object_path(node2, stk2);
    if (err) {
        $err("[compare_objects] Could not recover path to second object");
        ret = err;
        goto cleanup;
    }

    TreeNode* prev_node = NULL;
    size_t depth = 0;

    printf("  --- Common properties of '%s' and '%s' ---\n", obj1, obj2);
    while (!stack_empty(stk1) && !stack_empty(stk2)) {
        stack_err = stack_pop(stk1, &node1);
        if (stack_err) {
            ret = DEF_STACK_ERR;
            $err("[compare_objects] Error in stack while reading definition of first object");
            goto cleanup;
        }
        stack_err = stack_pop(stk2, &node2);
        if (stack_err) {
            ret = DEF_STACK_ERR;
            $err("[compare_objects] Error in stack while reading definition of first object");
            goto cleanup;
        }

        if (node1 == node2) {
            if (prev_node) {
                print_definition_item(prev_node, node1, depth);
                depth += 1;
            }
            prev_node = node1;
        } else break;
    }

    if (node1 != node2) {
        printf("  --- First distinction of '%s' ---\n", obj1);
        print_definition_item(prev_node, node1, depth);
        printf("  --- First distinction of '%s' ---\n", obj2);
        print_definition_item(prev_node, node2, depth);
    } else {
        printf("Objects are the same.\n");
    }
    printf("  --- End of comparison ---\n");

cleanup:
    stack_free(&stk1);
    stack_free(&stk2);
    return ret;
}

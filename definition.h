#include "stack.h"

typedef enum {
    DEF_OK = 0,
    DEF_TREE_ERR,
    DEF_STACK_ERR,
    DEF_ERR_NOT_FOUND,
} DefError;

DefError find_object(TreeNode* root, const char* def, TreeNode** result_node);
DefError save_object_path(TreeNode* node, Stack* stk);
DefError print_definition(TreeNode* root, const char* def);
DefError compare_objects(TreeNode* root, const char* obj1, const char* obj2);

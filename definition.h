#include "stack.h"

int find_object(TreeNode* root, const char* def, TreeNode** result_node);
int save_path_to_object(TreeNode* node, Stack* stk);
int print_definition(TreeNode* root, const char* def);

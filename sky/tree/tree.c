#include "tree.h"

/* 04 昆仑镜 · 镜纹解封。可在这里添加 static 辅助函数。 */
/* 两棵子树互为镜像：外侧配外侧、内侧配内侧，结构与符文值都要匹配 */
static bool mirror(TreeNode *a, TreeNode *b) {
    if (a == NULL && b == NULL) return true;
    if (a == NULL || b == NULL) return false;
    if (a->value != b->value) return false;
    return mirror(a->left, b->right) && mirror(a->right, b->left);
}

bool is_symmetric(TreeNode *root) {
    if (root == NULL) return true;
    return mirror(root->left, root->right);
}

/* 11 冰丝前的嘱托 */
int next_goals(const Goal tree[], int root, int out[]) {
    return -2;
}

/* 26 洞口授术 */
int prerequisites(const int parent[], const int learned[], int target, int out[]) {
    return -2;
}

/* 29 两回合内能赢吗 */
int victories(const Turn tree[], int out[MOVES]) {
    return -2;
}

// AVLTree.cpp - AVL tree insert with rotations, lookup and in-order walk.
#include "AVLTree.h"
#include "TextUtils.h"

// Empty tree.
AVLTree::AVLTree() {
    root = 0;
    count = 0;
    rotations = 0;
}

// Free every node.
AVLTree::~AVLTree() {
    clear();
}

// Delete all nodes (post-order: children before the parent).
void AVLTree::destroy(AVLNode* node) {
    if (node == 0) {
        return;
    }
    destroy(node->left);
    destroy(node->right);
    delete node;
}

// Empty the tree.
void AVLTree::clear() {
    destroy(root);
    root = 0;
    count = 0;
    rotations = 0;
}

// Height of a subtree; an empty subtree has height 0.
int AVLTree::heightOf(AVLNode* node) const {
    return node == 0 ? 0 : node->height;
}

// Balance factor = height(left) - height(right). Allowed values: -1, 0, +1.
int AVLTree::balanceOf(AVLNode* node) const {
    return heightOf(node->left) - heightOf(node->right);
}

// Recompute node->height from its children.
void AVLTree::updateHeight(AVLNode* node) {
    int hl = heightOf(node->left);
    int hr = heightOf(node->right);
    node->height = 1 + (hl > hr ? hl : hr);
}

// Right rotation: the left child L becomes the new root of this subtree.
//   before:  node has left child L and right subtree C; L has subtrees A and B.
//   after:   L has left subtree A and right child node; node has subtrees B and C.
//   (B moves from L's right side to node's left side; the in-order A L B node C is unchanged.)
AVLNode* AVLTree::rotateRight(AVLNode* node) {
    AVLNode* newRoot = node->left;
    node->left = newRoot->right;
    newRoot->right = node;
    updateHeight(node);
    updateHeight(newRoot);
    rotations++;
    return newRoot;
}

// Left rotation: mirror image of rotateRight; the right child becomes the root.
AVLNode* AVLTree::rotateLeft(AVLNode* node) {
    AVLNode* newRoot = node->right;
    node->right = newRoot->left;
    newRoot->left = node;
    updateHeight(node);
    updateHeight(newRoot);
    rotations++;
    return newRoot;
}

// Fix node if its balance factor became +2 or -2. Returns the subtree's new root.
AVLNode* AVLTree::rebalance(AVLNode* node) {
    updateHeight(node);
    int balance = balanceOf(node);
    if (balance > 1) {                          // left side too tall
        if (balanceOf(node->left) < 0) {        // LR case: first rotate the child left
            node->left = rotateLeft(node->left);
        }
        return rotateRight(node);               // LL case
    }
    if (balance < -1) {                         // right side too tall
        if (balanceOf(node->right) > 0) {       // RL case: first rotate the child right
            node->right = rotateRight(node->right);
        }
        return rotateLeft(node);                // RR case
    }
    return node;
}

// Normal recursive BST insert, then rebalance on the way back up.
AVLNode* AVLTree::insertAt(AVLNode* node, const std::string& key, int placeId) {
    if (node == 0) {
        AVLNode* leaf = new AVLNode;
        leaf->key = key;
        leaf->placeId = placeId;
        leaf->height = 1;
        leaf->left = 0;
        leaf->right = 0;
        count++;
        return leaf;
    }
    if (key < node->key) {
        node->left = insertAt(node->left, key, placeId);
    } else if (key > node->key) {
        node->right = insertAt(node->right, key, placeId);
    } else {
        return node;   // duplicate name: ignore
    }
    return rebalance(node);
}

// Insert using the normalised key of name.
void AVLTree::insert(const std::string& name, int placeId) {
    root = insertAt(root, makeKey(name), placeId);
}

// Iterative BST search: go left if smaller, right if bigger.
int AVLTree::find(const std::string& name) const {
    std::string key = makeKey(name);
    AVLNode* node = root;
    while (node != 0) {
        if (key == node->key) {
            return node->placeId;
        }
        node = (key < node->key) ? node->left : node->right;
    }
    return -1;
}

// In-order = left subtree, node, right subtree -> alphabetical order.
void AVLTree::inOrderAt(AVLNode* node, DynArray<int>& placeIds) const {
    if (node == 0) {
        return;
    }
    inOrderAt(node->left, placeIds);
    placeIds.add(node->placeId);
    inOrderAt(node->right, placeIds);
}

// Fill placeIds with every stored place in alphabetical order.
void AVLTree::inOrder(DynArray<int>& placeIds) const {
    placeIds.clear();
    inOrderAt(root, placeIds);
}

// Height of the whole tree.
int AVLTree::height() const {
    return heightOf(root);
}

// Number of names stored.
int AVLTree::size() const {
    return count;
}

// Number of rotations performed since the tree was created/cleared.
int AVLTree::rotationCount() const {
    return rotations;
}

// Recursively check the AVL rule and the stored heights.
bool AVLTree::isBalancedAt(AVLNode* node) const {
    if (node == 0) {
        return true;
    }
    int hl = heightOf(node->left);
    int hr = heightOf(node->right);
    int diff = hl - hr;
    if (diff > 1 || diff < -1) {
        return false;
    }
    if (node->height != 1 + (hl > hr ? hl : hr)) {
        return false;
    }
    return isBalancedAt(node->left) && isBalancedAt(node->right);
}

// True when every node satisfies the AVL rule.
bool AVLTree::isBalanced() const {
    return isBalancedAt(root);
}

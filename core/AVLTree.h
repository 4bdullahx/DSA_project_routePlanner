// AVLTree.h - self-balancing binary search tree keyed by place name.
// BST rule: keys in the left subtree < node key < keys in the right subtree.
// AVL rule: for every node, |height(left) - height(right)| <= 1.
// After each insert we walk back up and fix any node that breaks the AVL rule
// with one or two rotations (LL, RR, LR, RL cases). Lookup is O(log n).
#ifndef AVLTREE_H
#define AVLTREE_H

#include <string>
#include "DynArray.h"

struct AVLNode {
    std::string key;   // normalised name, e.g. "lahore fort" (see makeKey)
    int placeId;       // index of the place in CityMap
    int height;        // height of this subtree (a leaf has height 1)
    AVLNode* left;
    AVLNode* right;
};

class AVLTree {
public:
    AVLTree();
    ~AVLTree();
    AVLTree(const AVLTree& other) = delete;
    AVLTree& operator=(const AVLTree& other) = delete;

    void insert(const std::string& name, int placeId);  // add a name (duplicates ignored)
    int find(const std::string& name) const;             // place id for a typed name, or -1
    void inOrder(DynArray<int>& placeIds) const;         // place ids in alphabetical order
    int height() const;                                  // height of the whole tree (0 if empty)
    int size() const;                                    // number of names stored
    bool isBalanced() const;                             // checks the AVL rule at every node
    int rotationCount() const;                           // rotations done so far (for the viva)
    void clear();                                        // delete every node

private:
    AVLNode* root;
    int count;
    int rotations;

    AVLNode* insertAt(AVLNode* node, const std::string& key, int placeId);
    AVLNode* rebalance(AVLNode* node);
    AVLNode* rotateRight(AVLNode* node);
    AVLNode* rotateLeft(AVLNode* node);
    int heightOf(AVLNode* node) const;
    int balanceOf(AVLNode* node) const;
    void updateHeight(AVLNode* node);
    void inOrderAt(AVLNode* node, DynArray<int>& placeIds) const;
    bool isBalancedAt(AVLNode* node) const;
    void destroy(AVLNode* node);
};

#endif

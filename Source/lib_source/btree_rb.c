/*
 * SPDX-License-Identifier: BSD-2-Clause
 * Copyright 2026 amigazen project
 *
 * btree_rb.c - red/black balanced binary tree operations
 */

#include <exec/types.h>
#include "private/bt_intern.h"

static LONG bt_RB_Color(struct BTNode *node)
{
    if (node == NULL) {
        return BT_RB_BLACK;
    }
    return node->bn_Balance;
}

static void bt_RB_SetColor(struct BTNode *node, LONG color)
{
    if (node != NULL) {
        node->bn_Balance = color;
    }
}

static void bt_RB_SetChild(struct BTTree *tree, struct BTNode *parent,
    struct BTNode *oldChild, struct BTNode *newChild)
{
    if (parent == NULL) {
        tree->bt_Root = newChild;
        return;
    }
    if (parent->bn_Left == oldChild) {
        parent->bn_Left = newChild;
    } else {
        parent->bn_Right = newChild;
    }
}

static void bt_RB_RotateLeft(struct BTTree *tree, struct BTNode *node)
{
    struct BTNode *rightChild;

    rightChild = node->bn_Right;
    node->bn_Right = rightChild->bn_Left;
    if (rightChild->bn_Left != NULL) {
        rightChild->bn_Left->bn_Parent = node;
    }

    rightChild->bn_Parent = node->bn_Parent;
    bt_RB_SetChild(tree, node->bn_Parent, node, rightChild);
    rightChild->bn_Left = node;
    node->bn_Parent = rightChild;
}

static void bt_RB_RotateRight(struct BTTree *tree, struct BTNode *node)
{
    struct BTNode *leftChild;

    leftChild = node->bn_Left;
    node->bn_Left = leftChild->bn_Right;
    if (leftChild->bn_Right != NULL) {
        leftChild->bn_Right->bn_Parent = node;
    }

    leftChild->bn_Parent = node->bn_Parent;
    bt_RB_SetChild(tree, node->bn_Parent, node, leftChild);
    leftChild->bn_Right = node;
    node->bn_Parent = leftChild;
}

static void bt_RB_InsertFixup(struct BTTree *tree, struct BTNode *node)
{
    struct BTNode *parent;
    struct BTNode *grandparent;
    struct BTNode *uncle;

    while (node != tree->bt_Root && bt_RB_Color(node->bn_Parent) == BT_RB_RED) {
        parent = node->bn_Parent;
        grandparent = parent->bn_Parent;
        if (parent == grandparent->bn_Left) {
            uncle = grandparent->bn_Right;
            if (bt_RB_Color(uncle) == BT_RB_RED) {
                bt_RB_SetColor(parent, BT_RB_BLACK);
                bt_RB_SetColor(uncle, BT_RB_BLACK);
                bt_RB_SetColor(grandparent, BT_RB_RED);
                node = grandparent;
            } else {
                if (node == parent->bn_Right) {
                    node = parent;
                    bt_RB_RotateLeft(tree, node);
                    parent = node->bn_Parent;
                }
                bt_RB_SetColor(parent, BT_RB_BLACK);
                bt_RB_SetColor(grandparent, BT_RB_RED);
                bt_RB_RotateRight(tree, grandparent);
            }
        } else {
            uncle = grandparent->bn_Left;
            if (bt_RB_Color(uncle) == BT_RB_RED) {
                bt_RB_SetColor(parent, BT_RB_BLACK);
                bt_RB_SetColor(uncle, BT_RB_BLACK);
                bt_RB_SetColor(grandparent, BT_RB_RED);
                node = grandparent;
            } else {
                if (node == parent->bn_Left) {
                    node = parent;
                    bt_RB_RotateRight(tree, node);
                    parent = node->bn_Parent;
                }
                bt_RB_SetColor(parent, BT_RB_BLACK);
                bt_RB_SetColor(grandparent, BT_RB_RED);
                bt_RB_RotateLeft(tree, grandparent);
            }
        }
    }
    bt_RB_SetColor(tree->bt_Root, BT_RB_BLACK);
}

static void bt_RB_Transplant(struct BTTree *tree, struct BTNode *oldNode,
    struct BTNode *newNode)
{
    if (oldNode->bn_Parent == NULL) {
        tree->bt_Root = newNode;
    } else if (oldNode == oldNode->bn_Parent->bn_Left) {
        oldNode->bn_Parent->bn_Left = newNode;
    } else {
        oldNode->bn_Parent->bn_Right = newNode;
    }
    if (newNode != NULL) {
        newNode->bn_Parent = oldNode->bn_Parent;
    }
}

static void bt_RB_DeleteFixup(struct BTTree *tree, struct BTNode *node,
    struct BTNode *parent)
{
    struct BTNode *sibling;

    while (node != tree->bt_Root && bt_RB_Color(node) == BT_RB_BLACK) {
        if (parent == NULL) {
            break;
        }
        if (node == parent->bn_Left) {
            sibling = parent->bn_Right;
            if (bt_RB_Color(sibling) == BT_RB_RED) {
                bt_RB_SetColor(sibling, BT_RB_BLACK);
                bt_RB_SetColor(parent, BT_RB_RED);
                bt_RB_RotateLeft(tree, parent);
                sibling = parent->bn_Right;
            }
            if (bt_RB_Color(sibling->bn_Left) == BT_RB_BLACK &&
                bt_RB_Color(sibling->bn_Right) == BT_RB_BLACK) {
                bt_RB_SetColor(sibling, BT_RB_RED);
                node = parent;
                parent = node->bn_Parent;
            } else {
                if (bt_RB_Color(sibling->bn_Right) == BT_RB_BLACK) {
                    bt_RB_SetColor(sibling->bn_Left, BT_RB_BLACK);
                    bt_RB_SetColor(sibling, BT_RB_RED);
                    bt_RB_RotateRight(tree, sibling);
                    sibling = parent->bn_Right;
                }
                bt_RB_SetColor(sibling, bt_RB_Color(parent));
                bt_RB_SetColor(parent, BT_RB_BLACK);
                bt_RB_SetColor(sibling->bn_Right, BT_RB_BLACK);
                bt_RB_RotateLeft(tree, parent);
                node = tree->bt_Root;
                parent = node->bn_Parent;
            }
        } else {
            sibling = parent->bn_Left;
            if (bt_RB_Color(sibling) == BT_RB_RED) {
                bt_RB_SetColor(sibling, BT_RB_BLACK);
                bt_RB_SetColor(parent, BT_RB_RED);
                bt_RB_RotateRight(tree, parent);
                sibling = parent->bn_Left;
            }
            if (bt_RB_Color(sibling->bn_Right) == BT_RB_BLACK &&
                bt_RB_Color(sibling->bn_Left) == BT_RB_BLACK) {
                bt_RB_SetColor(sibling, BT_RB_RED);
                node = parent;
                parent = node->bn_Parent;
            } else {
                if (bt_RB_Color(sibling->bn_Left) == BT_RB_BLACK) {
                    bt_RB_SetColor(sibling->bn_Right, BT_RB_BLACK);
                    bt_RB_SetColor(sibling, BT_RB_RED);
                    bt_RB_RotateLeft(tree, sibling);
                    sibling = parent->bn_Left;
                }
                bt_RB_SetColor(sibling, bt_RB_Color(parent));
                bt_RB_SetColor(parent, BT_RB_BLACK);
                bt_RB_SetColor(sibling->bn_Left, BT_RB_BLACK);
                bt_RB_RotateRight(tree, parent);
                node = tree->bt_Root;
                parent = node->bn_Parent;
            }
        }
    }
    bt_RB_SetColor(node, BT_RB_BLACK);
}

struct BTNode *bt_RB_Find(struct BTTree *tree, CONST_APTR key)
{
    struct BTNode *current;
    LONG cmp;

    current = tree->bt_Root;
    while (current != NULL) {
        cmp = tree->bt_Args.Compare(tree->bt_Args.UserData, key, current->bn_Key);
        if (cmp == 0) {
            return current;
        }
        if (cmp < 0) {
            current = current->bn_Left;
        } else {
            current = current->bn_Right;
        }
    }
    return NULL;
}

struct BTNode *bt_RB_Insert(struct BTTree *tree, CONST_APTR key, CONST_APTR data)
{
    struct BTNode *newNode;
    struct BTNode *parent;
    struct BTNode *current;
    LONG cmp;

    newNode = bt_CreateNode(tree, key, data);
    if (newNode == NULL) {
        return NULL;
    }
    bt_RB_SetColor(newNode, BT_RB_RED);

    parent = NULL;
    current = tree->bt_Root;
    while (current != NULL) {
        parent = current;
        cmp = tree->bt_Args.Compare(tree->bt_Args.UserData, key, current->bn_Key);
        if (cmp < 0) {
            current = current->bn_Left;
        } else {
            current = current->bn_Right;
        }
    }

    newNode->bn_Parent = parent;
    if (parent == NULL) {
        tree->bt_Root = newNode;
    } else {
        cmp = tree->bt_Args.Compare(tree->bt_Args.UserData, key, parent->bn_Key);
        if (cmp < 0) {
            parent->bn_Left = newNode;
        } else {
            parent->bn_Right = newNode;
        }
    }

    bt_RB_InsertFixup(tree, newNode);
    tree->bt_Size++;
    bt_UpdateHeight(tree);
    return newNode;
}

void bt_RB_Delete(struct BTTree *tree, struct BTNode *node)
{
    struct BTNode *successor;
    struct BTNode *child;
    struct BTNode *fixNode;
    struct BTNode *fixParent;
    LONG originalColor;

    if (tree == NULL || node == NULL) {
        return;
    }

    if (node->bn_Left != NULL && node->bn_Right != NULL) {
        successor = bt_FindSuccessor(node);
        bt_SwapNodePayload(node, successor);
        node = successor;
    }

    child = node->bn_Left;
    if (child == NULL) {
        child = node->bn_Right;
    }

    fixNode = child;
    fixParent = node->bn_Parent;
    originalColor = bt_RB_Color(node);

    bt_RB_Transplant(tree, node, child);
    bt_DestroyNode(tree, node);

    if (originalColor == BT_RB_BLACK) {
        if (fixNode != NULL) {
            bt_RB_DeleteFixup(tree, fixNode, fixParent);
        } else if (fixParent != NULL) {
            bt_RB_DeleteFixup(tree, fixNode, fixParent);
        }
    }

    tree->bt_Size--;
    bt_UpdateHeight(tree);
}

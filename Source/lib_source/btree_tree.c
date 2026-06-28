/*
 * SPDX-License-Identifier: BSD-2-Clause
 * Copyright 2026 amigazen project
 *
 * btree_tree.c - tree lifecycle, traversal, and shared helpers
 */

#define __USE_SYSBASE

#include <exec/types.h>
#include <exec/memory.h>

#include <clib/compiler-specific.h>
#include "private/bt_intern.h"

/*
 * User-supplied Alloc/Free hooks run in the application; call them with
 * __stdargs function pointers when invoked from this __saveds library.
 */
typedef APTR __STDARGS__ (*BTUserAllocFunc)(APTR userdata, ULONG size);
typedef void __STDARGS__ (*BTUserFreeFunc)(APTR userdata, APTR mem, ULONG size);

static APTR bt_CallUserAlloc(const struct BTArgArray *argArray, ULONG size)
{
    return bt_UserAlloc(argArray, size);
}

static void bt_CallUserFree(const struct BTArgArray *argArray, APTR ptr, ULONG size)
{
    bt_UserFree(argArray, ptr, size);
}

APTR bt_UserAlloc(const struct BTArgArray *argArray, ULONG size)
{
    BTUserAllocFunc fn;

    fn = (BTUserAllocFunc)argArray->Alloc;
    return fn(argArray->UserData, size);
}

void bt_UserFree(const struct BTArgArray *argArray, APTR ptr, ULONG size)
{
    BTUserFreeFunc fn;

    fn = (BTUserFreeFunc)argArray->Free;
    fn(argArray->UserData, ptr, size);
}

APTR bt_Alloc(struct BTTree *tree, ULONG size)
{
    if (tree != NULL && tree->bt_Args.Alloc != NULL) {
        return bt_CallUserAlloc(&tree->bt_Args, size);
    }
    return NULL;
}

void bt_Free(struct BTTree *tree, APTR ptr, ULONG size)
{
    if (tree != NULL && tree->bt_Args.Free != NULL && ptr != NULL) {
        bt_CallUserFree(&tree->bt_Args, ptr, size);
    }
}

struct BTNode *bt_CreateNode(struct BTTree *tree, CONST_APTR key, CONST_APTR data)
{
    struct BTNode *node;

    node = (struct BTNode *)bt_Alloc(tree, sizeof(struct BTNode));
    if (node == NULL) {
        return NULL;
    }

    node->bn_Key = (APTR)key;
    node->bn_Data = (APTR)data;
    node->bn_Left = NULL;
    node->bn_Right = NULL;
    node->bn_Parent = NULL;
    node->bn_Balance = BT_AVL_BALANCED;
    return node;
}

void bt_FreeNode(struct BTTree *tree, struct BTNode *node)
{
    if (node != NULL) {
        bt_Free(tree, node, sizeof(struct BTNode));
    }
}

void bt_DestroyNode(struct BTTree *tree, struct BTNode *node)
{
    if (tree == NULL || node == NULL) {
        return;
    }

    if (tree->bt_Args.DestroyKey != NULL && node->bn_Key != NULL) {
        tree->bt_Args.DestroyKey(tree->bt_Args.UserData, node->bn_Key);
    }
    if (tree->bt_Args.DestroyData != NULL && node->bn_Data != NULL) {
        tree->bt_Args.DestroyData(tree->bt_Args.UserData, node->bn_Data);
    }
    bt_FreeNode(tree, node);
}

void bt_DeleteSubtree(struct BTTree *tree, struct BTNode *node)
{
    if (node == NULL) {
        return;
    }

    bt_DeleteSubtree(tree, node->bn_Left);
    bt_DeleteSubtree(tree, node->bn_Right);
    bt_DestroyNode(tree, node);
}

void bt_SwapNodePayload(struct BTNode *a, struct BTNode *b)
{
    APTR tmpKey;
    APTR tmpData;

    if (a == NULL || b == NULL) {
        return;
    }

    tmpKey = a->bn_Key;
    tmpData = a->bn_Data;
    a->bn_Key = b->bn_Key;
    a->bn_Data = b->bn_Data;
    b->bn_Key = tmpKey;
    b->bn_Data = tmpData;
}

ULONG bt_CalculateHeight(struct BTNode *node)
{
    ULONG leftHeight;
    ULONG rightHeight;

    if (node == NULL) {
        return 0;
    }

    leftHeight = bt_CalculateHeight(node->bn_Left);
    rightHeight = bt_CalculateHeight(node->bn_Right);
    if (leftHeight > rightHeight) {
        return leftHeight + 1;
    }
    return rightHeight + 1;
}

void bt_UpdateHeight(struct BTTree *tree)
{
    if (tree == NULL) {
        return;
    }
    if (tree->bt_Root != NULL) {
        tree->bt_Height = bt_CalculateHeight(tree->bt_Root);
    } else {
        tree->bt_Height = 0;
    }
}

struct BTNode *bt_FindMin(struct BTNode *node)
{
    while (node != NULL && node->bn_Left != NULL) {
        node = node->bn_Left;
    }
    return node;
}

struct BTNode *bt_FindMax(struct BTNode *node)
{
    while (node != NULL && node->bn_Right != NULL) {
        node = node->bn_Right;
    }
    return node;
}

struct BTNode *bt_FindSuccessor(struct BTNode *node)
{
    struct BTNode *parent;

    if (node == NULL) {
        return NULL;
    }
    if (node->bn_Right != NULL) {
        return bt_FindMin(node->bn_Right);
    }

    parent = node->bn_Parent;
    while (parent != NULL && node == parent->bn_Right) {
        node = parent;
        parent = parent->bn_Parent;
    }
    return parent;
}

struct BTNode *bt_FindPredecessor(struct BTNode *node)
{
    struct BTNode *parent;

    if (node == NULL) {
        return NULL;
    }
    if (node->bn_Left != NULL) {
        return bt_FindMax(node->bn_Left);
    }

    parent = node->bn_Parent;
    while (parent != NULL && node == parent->bn_Left) {
        node = parent;
        parent = parent->bn_Parent;
    }
    return parent;
}

struct BTNode *bt_FindLowerBound(struct BTTree *tree, CONST_APTR lowKey)
{
    struct BTNode *current;
    struct BTNode *best;
    LONG cmp;

    if (tree == NULL || lowKey == NULL) {
        return NULL;
    }

    current = tree->bt_Root;
    best = NULL;
    while (current != NULL) {
        cmp = tree->bt_Args.Compare(tree->bt_Args.UserData, current->bn_Key, lowKey);
        if (cmp < 0) {
            current = current->bn_Right;
        } else {
            best = current;
            current = current->bn_Left;
        }
    }
    return best;
}

APTR bt_CreateTree(ULONG type, const struct BTArgArray *argArray)
{
    struct BTTree *tree;

    if (argArray == NULL || argArray->Alloc == NULL ||
        argArray->Free == NULL || argArray->Compare == NULL) {
        return NULL;
    }

    if (type == BT_DEFAULT) {
        type = BT_AVL_TREE;
    }
    if (type != BT_AVL_TREE && type != BT_RED_BLACK_TREE) {
        return NULL;
    }

    tree = (struct BTTree *)bt_CallUserAlloc(argArray, sizeof(struct BTTree));
    if (tree == NULL) {
        return NULL;
    }

    tree->bt_Type = type;
    tree->bt_Root = NULL;
    tree->bt_Size = 0;
    tree->bt_Height = 0;
    tree->bt_Args = *argArray;
    return (APTR)tree;
}

void bt_DeleteTree(APTR tree)
{
    struct BTTree *btree;

    btree = (struct BTTree *)tree;
    if (btree == NULL) {
        return;
    }

    bt_FlushTree(tree);
    bt_Free(btree, btree, sizeof(struct BTTree));
}

void bt_FlushTree(APTR tree)
{
    struct BTTree *btree;

    btree = (struct BTTree *)tree;
    if (btree == NULL) {
        return;
    }

    bt_DeleteSubtree(btree, btree->bt_Root);
    btree->bt_Root = NULL;
    btree->bt_Size = 0;
    btree->bt_Height = 0;
}

APTR bt_InsertTreeNode(APTR tree, CONST_APTR key, CONST_APTR data)
{
    struct BTTree *btree;
    struct BTNode *node;

    btree = (struct BTTree *)tree;
    if (btree == NULL || key == NULL) {
        return NULL;
    }

    node = NULL;
    if (btree->bt_Type == BT_AVL_TREE) {
        node = bt_AVL_Insert(btree, key, data);
    } else if (btree->bt_Type == BT_RED_BLACK_TREE) {
        node = bt_RB_Insert(btree, key, data);
    }
    return (APTR)node;
}

void bt_DeleteTreeNode(APTR tree, APTR node)
{
    struct BTTree *btree;

    btree = (struct BTTree *)tree;
    if (btree == NULL || node == NULL) {
        return;
    }

    if (btree->bt_Type == BT_AVL_TREE) {
        bt_AVL_Delete(btree, (struct BTNode *)node);
    } else if (btree->bt_Type == BT_RED_BLACK_TREE) {
        bt_RB_Delete(btree, (struct BTNode *)node);
    }
}

APTR bt_GetTreeNodeKey(CONST_APTR tree, CONST_APTR node)
{
    struct BTNode *btnode;

    btnode = (struct BTNode *)node;
    if (btnode == NULL) {
        return NULL;
    }
    return btnode->bn_Key;
}

APTR bt_GetTreeNodeData(CONST_APTR tree, CONST_APTR node)
{
    struct BTNode *btnode;

    btnode = (struct BTNode *)node;
    if (btnode == NULL) {
        return NULL;
    }
    return btnode->bn_Data;
}

APTR bt_SetTreeNodeData(CONST_APTR tree, APTR node, CONST_APTR newData)
{
    struct BTNode *btnode;
    APTR oldData;

    btnode = (struct BTNode *)node;
    if (btnode == NULL) {
        return NULL;
    }

    oldData = btnode->bn_Data;
    btnode->bn_Data = (APTR)newData;
    return oldData;
}

APTR bt_FindTreeNodeByKey(CONST_APTR tree, CONST_APTR key)
{
    struct BTTree *btree;
    struct BTNode *node;

    btree = (struct BTTree *)tree;
    if (btree == NULL || key == NULL) {
        return NULL;
    }

    node = NULL;
    if (btree->bt_Type == BT_AVL_TREE) {
        node = bt_AVL_Find(btree, key);
    } else if (btree->bt_Type == BT_RED_BLACK_TREE) {
        node = bt_RB_Find(btree, key);
    }
    return (APTR)node;
}

static void bt_FindByDataWalk(struct BTNode *node, CONST_APTR data, struct BTNode **found)
{
    if (node == NULL || *found != NULL) {
        return;
    }

    if (node->bn_Data == data) {
        *found = node;
        return;
    }

    bt_FindByDataWalk(node->bn_Left, data, found);
    if (*found == NULL) {
        bt_FindByDataWalk(node->bn_Right, data, found);
    }
}

APTR bt_FindTreeNodeByData(CONST_APTR tree, CONST_APTR data)
{
    struct BTTree *btree;
    struct BTNode *found;

    btree = (struct BTTree *)tree;
    if (btree == NULL || data == NULL) {
        return NULL;
    }

    found = NULL;
    bt_FindByDataWalk(btree->bt_Root, data, &found);
    return (APTR)found;
}

APTR bt_MinTreeNode(CONST_APTR tree)
{
    struct BTTree *btree;

    btree = (struct BTTree *)tree;
    if (btree == NULL || btree->bt_Root == NULL) {
        return NULL;
    }
    return (APTR)bt_FindMin(btree->bt_Root);
}

APTR bt_MaxTreeNode(CONST_APTR tree)
{
    struct BTTree *btree;

    btree = (struct BTTree *)tree;
    if (btree == NULL || btree->bt_Root == NULL) {
        return NULL;
    }
    return (APTR)bt_FindMax(btree->bt_Root);
}

APTR bt_SuccTreeNode(CONST_APTR tree, CONST_APTR node)
{
    return (APTR)bt_FindSuccessor((struct BTNode *)node);
}

APTR bt_PredTreeNode(CONST_APTR tree, CONST_APTR node)
{
    return (APTR)bt_FindPredecessor((struct BTNode *)node);
}

ULONG bt_ForTreeNodes(CONST_APTR tree, BTForNodeFunc nodeFunc, CONST_APTR userData)
{
    struct BTTree *btree;
    struct BTNode *node;
    ULONG count;

    btree = (struct BTTree *)tree;
    count = 0;
    if (btree == NULL || nodeFunc == NULL || btree->bt_Root == NULL) {
        return 0;
    }

    node = bt_FindMin(btree->bt_Root);
    while (node != NULL) {
        /* Invoke app callback like BTArgArray->Compare (plain fn ptr, not LVO). */
        nodeFunc(userData, (CONST_APTR)node);
        count++;
        node = bt_FindSuccessor(node);
    }
    return count;
}

ULONG bt_EnumTreeNodes(CONST_APTR tree, CONST_APTR lowKey, CONST_APTR highKey,
    BTEnumNodeFunc nodeFunc, CONST_APTR userData)
{
    struct BTTree *btree;
    struct BTNode *node;
    ULONG count;
    LONG cmp;

    btree = (struct BTTree *)tree;
    count = 0;
    if (btree == NULL || nodeFunc == NULL) {
        return 0;
    }

    if (lowKey != NULL) {
        node = bt_FindLowerBound(btree, lowKey);
    } else if (btree->bt_Root != NULL) {
        node = bt_FindMin(btree->bt_Root);
    } else {
        node = NULL;
    }

    while (node != NULL) {
        if (highKey != NULL) {
            cmp = btree->bt_Args.Compare(btree->bt_Args.UserData, node->bn_Key, highKey);
            if (cmp > 0) {
                break;
            }
        }
        if (!nodeFunc(userData, (CONST_APTR)node)) {
            break;
        }
        count++;
        node = bt_FindSuccessor(node);
    }
    return count;
}

ULONG bt_GetTreeSize(CONST_APTR tree)
{
    struct BTTree *btree;

    btree = (struct BTTree *)tree;
    if (btree == NULL) {
        return 0;
    }
    return btree->bt_Size;
}

ULONG bt_GetTreeHeight(CONST_APTR tree)
{
    struct BTTree *btree;

    btree = (struct BTTree *)tree;
    if (btree == NULL) {
        return 0;
    }
    return btree->bt_Height;
}

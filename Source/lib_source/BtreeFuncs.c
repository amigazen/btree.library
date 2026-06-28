/*
 * SPDX-License-Identifier: BSD-2-Clause
 * Copyright 2026 amigazen project
 *
 * BtreeFuncs.c - LVO trap handlers for btree.library
 *
 * Register a0, a1, d0, d1 are scratch on entry to each LVO.  Copy __REG__
 * parameters to locals before calling other functions (CLib39x / SAS/C rule).
 */

#define __USE_SYSBASE

#include <exec/types.h>
#include "BtreeFuncs.h"
#include "private/bt_intern.h"

APTR
__ASM__ __SAVE_DS__ CreateTree(
    __REG__(d0, ULONG type),
    __REG__(a0, const struct BTArgArray *argArray))
{
    ULONG treeType;
    const struct BTArgArray *args;
    struct BTArgArray localArgs;
    struct BTTree *tree;

    treeType = type;
    args = argArray;
    tree = NULL;

    if (args == NULL) {
        return NULL;
    }

    localArgs = *args;

    if (localArgs.Alloc == NULL || localArgs.Free == NULL ||
        localArgs.Compare == NULL) {
        return NULL;
    }

    if (treeType == BT_DEFAULT) {
        treeType = BT_AVL_TREE;
    }
    if (treeType != BT_AVL_TREE && treeType != BT_RED_BLACK_TREE) {
        return NULL;
    }

    tree = (struct BTTree *)bt_UserAlloc(&localArgs, sizeof(struct BTTree));
    if (tree == NULL) {
        return NULL;
    }

    tree->bt_Type = treeType;
    tree->bt_Root = NULL;
    tree->bt_Size = 0;
    tree->bt_Height = 0;
    tree->bt_Args = localArgs;
    return (APTR)tree;
}

void
__ASM__ __SAVE_DS__ DeleteTree(__REG__(a0, APTR tree))
{
    APTR localTree;

    localTree = tree;
    bt_DeleteTree(localTree);
}

APTR
__ASM__ __SAVE_DS__ InsertTreeNode(
    __REG__(a0, APTR tree),
    __REG__(a1, CONST_APTR key),
    __REG__(a2, CONST_APTR data))
{
    APTR localTree;
    CONST_APTR localKey;
    CONST_APTR localData;

    localTree = tree;
    localKey = key;
    localData = data;
    return bt_InsertTreeNode(localTree, localKey, localData);
}

void
__ASM__ __SAVE_DS__ DeleteTreeNode(
    __REG__(a0, APTR tree),
    __REG__(a1, APTR node))
{
    APTR localTree;
    APTR localNode;

    localTree = tree;
    localNode = node;
    bt_DeleteTreeNode(localTree, localNode);
}

APTR
__ASM__ __SAVE_DS__ GetTreeNodeKey(
    __REG__(a0, CONST_APTR tree),
    __REG__(a1, CONST_APTR node))
{
    CONST_APTR localTree;
    CONST_APTR localNode;

    localTree = tree;
    localNode = node;
    return bt_GetTreeNodeKey(localTree, localNode);
}

APTR
__ASM__ __SAVE_DS__ GetTreeNodeData(
    __REG__(a0, CONST_APTR tree),
    __REG__(a1, CONST_APTR node))
{
    CONST_APTR localTree;
    CONST_APTR localNode;

    localTree = tree;
    localNode = node;
    return bt_GetTreeNodeData(localTree, localNode);
}

APTR
__ASM__ __SAVE_DS__ SuccTreeNode(
    __REG__(a0, CONST_APTR tree),
    __REG__(a1, CONST_APTR node))
{
    CONST_APTR localTree;
    CONST_APTR localNode;

    localTree = tree;
    localNode = node;
    return bt_SuccTreeNode(localTree, localNode);
}

APTR
__ASM__ __SAVE_DS__ PredTreeNode(
    __REG__(a0, CONST_APTR tree),
    __REG__(a1, CONST_APTR node))
{
    CONST_APTR localTree;
    CONST_APTR localNode;

    localTree = tree;
    localNode = node;
    return bt_PredTreeNode(localTree, localNode);
}

APTR
__ASM__ __SAVE_DS__ MinTreeNode(__REG__(a0, CONST_APTR tree))
{
    CONST_APTR localTree;

    localTree = tree;
    return bt_MinTreeNode(localTree);
}

APTR
__ASM__ __SAVE_DS__ MaxTreeNode(__REG__(a0, CONST_APTR tree))
{
    CONST_APTR localTree;

    localTree = tree;
    return bt_MaxTreeNode(localTree);
}

APTR
__ASM__ __SAVE_DS__ FindTreeNodeByKey(
    __REG__(a0, CONST_APTR tree),
    __REG__(a1, CONST_APTR key))
{
    CONST_APTR localTree;
    CONST_APTR localKey;

    localTree = tree;
    localKey = key;
    return bt_FindTreeNodeByKey(localTree, localKey);
}

APTR
__ASM__ __SAVE_DS__ FindTreeNodeByData(
    __REG__(a0, CONST_APTR tree),
    __REG__(a1, CONST_APTR data))
{
    CONST_APTR localTree;
    CONST_APTR localData;

    localTree = tree;
    localData = data;
    return bt_FindTreeNodeByData(localTree, localData);
}

ULONG
__ASM__ __SAVE_DS__ ForTreeNodes(
    __REG__(a0, CONST_APTR tree),
    __REG__(a1, void (*nodeFunc)(APTR userData, CONST_APTR node)),
    __REG__(a2, CONST_APTR userData))
{
    CONST_APTR localTree;
    BTForNodeFunc localFunc;
    CONST_APTR localUserData;

    localTree = tree;
    localFunc = (BTForNodeFunc)nodeFunc;
    localUserData = userData;
    return bt_ForTreeNodes(localTree, localFunc, localUserData);
}

ULONG
__ASM__ __SAVE_DS__ EnumTreeNodes(
    __REG__(a0, CONST_APTR tree),
    __REG__(a1, CONST_APTR lowKey),
    __REG__(a2, CONST_APTR highKey),
    __REG__(a3, LONG (*nodeFunc)(APTR userData, CONST_APTR node)),
    __REG__(a4, CONST_APTR userData))
{
    CONST_APTR localTree;
    CONST_APTR localLowKey;
    CONST_APTR localHighKey;
    BTEnumNodeFunc localFunc;
    CONST_APTR localUserData;

    localTree = tree;
    localLowKey = lowKey;
    localHighKey = highKey;
    localFunc = (BTEnumNodeFunc)nodeFunc;
    localUserData = userData;
    return bt_EnumTreeNodes(localTree, localLowKey, localHighKey,
        localFunc, localUserData);
}

ULONG
__ASM__ __SAVE_DS__ GetTreeSize(__REG__(a0, CONST_APTR tree))
{
    CONST_APTR localTree;

    localTree = tree;
    return bt_GetTreeSize(localTree);
}

ULONG
__ASM__ __SAVE_DS__ GetTreeHeight(__REG__(a0, CONST_APTR tree))
{
    CONST_APTR localTree;

    localTree = tree;
    return bt_GetTreeHeight(localTree);
}

void
__ASM__ __SAVE_DS__ FlushTree(__REG__(a0, APTR tree))
{
    APTR localTree;

    localTree = tree;
    bt_FlushTree(localTree);
}

APTR
__ASM__ __SAVE_DS__ SetTreeNodeData(
    __REG__(a0, CONST_APTR tree),
    __REG__(a1, APTR node),
    __REG__(a2, CONST_APTR newData))
{
    CONST_APTR localTree;
    APTR localNode;
    CONST_APTR localNewData;

    localTree = tree;
    localNode = node;
    localNewData = newData;
    return bt_SetTreeNodeData(localTree, localNode, localNewData);
}

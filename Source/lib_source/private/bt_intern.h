/*
 * SPDX-License-Identifier: BSD-2-Clause
 * Copyright 2026 amigazen project
 *
 * bt_intern.h - internal btree.library structures
 */

#ifndef BTREE_PRIVATE_BT_INTERN_H
#define BTREE_PRIVATE_BT_INTERN_H

#include <exec/types.h>
#include <libraries/btree.h>

typedef void (*BTForNodeFunc)(APTR userData, CONST_APTR node);
typedef LONG (*BTEnumNodeFunc)(APTR userData, CONST_APTR node);

struct BTNode
{
    APTR            bn_Key;
    APTR            bn_Data;
    struct BTNode  *bn_Left;
    struct BTNode  *bn_Right;
    struct BTNode  *bn_Parent;
    LONG            bn_Balance;
};

struct BTTree
{
    ULONG           bt_Type;
    struct BTNode  *bt_Root;
    ULONG           bt_Size;
    ULONG           bt_Height;
    struct BTArgArray bt_Args;
};

#define BT_AVL_LEFT_HEAVY   (-1)
#define BT_AVL_BALANCED      0
#define BT_AVL_RIGHT_HEAVY   1

#define BT_RB_RED            0
#define BT_RB_BLACK          1

APTR bt_UserAlloc(const struct BTArgArray *argArray, ULONG size);
void bt_UserFree(const struct BTArgArray *argArray, APTR ptr, ULONG size);

APTR bt_CreateTree(ULONG type, const struct BTArgArray *argArray);
void bt_DeleteTree(APTR tree);
APTR bt_InsertTreeNode(APTR tree, CONST_APTR key, CONST_APTR data);
void bt_DeleteTreeNode(APTR tree, APTR node);
APTR bt_GetTreeNodeKey(CONST_APTR tree, CONST_APTR node);
APTR bt_GetTreeNodeData(CONST_APTR tree, CONST_APTR node);
APTR bt_SetTreeNodeData(CONST_APTR tree, APTR node, CONST_APTR newData);
APTR bt_FindTreeNodeByKey(CONST_APTR tree, CONST_APTR key);
APTR bt_FindTreeNodeByData(CONST_APTR tree, CONST_APTR data);
APTR bt_MinTreeNode(CONST_APTR tree);
APTR bt_MaxTreeNode(CONST_APTR tree);
APTR bt_SuccTreeNode(CONST_APTR tree, CONST_APTR node);
APTR bt_PredTreeNode(CONST_APTR tree, CONST_APTR node);
ULONG bt_ForTreeNodes(CONST_APTR tree, BTForNodeFunc nodeFunc, CONST_APTR userData);
ULONG bt_EnumTreeNodes(CONST_APTR tree, CONST_APTR lowKey, CONST_APTR highKey,
    BTEnumNodeFunc nodeFunc, CONST_APTR userData);
ULONG bt_GetTreeSize(CONST_APTR tree);
ULONG bt_GetTreeHeight(CONST_APTR tree);
void bt_FlushTree(APTR tree);

APTR bt_Alloc(struct BTTree *tree, ULONG size);
void bt_Free(struct BTTree *tree, APTR ptr, ULONG size);
struct BTNode *bt_CreateNode(struct BTTree *tree, CONST_APTR key, CONST_APTR data);
void bt_DestroyNode(struct BTTree *tree, struct BTNode *node);
void bt_FreeNode(struct BTTree *tree, struct BTNode *node);
void bt_DeleteSubtree(struct BTTree *tree, struct BTNode *node);
void bt_UpdateHeight(struct BTTree *tree);
ULONG bt_CalculateHeight(struct BTNode *node);
struct BTNode *bt_FindMin(struct BTNode *node);
struct BTNode *bt_FindMax(struct BTNode *node);
struct BTNode *bt_FindSuccessor(struct BTNode *node);
struct BTNode *bt_FindPredecessor(struct BTNode *node);
struct BTNode *bt_FindLowerBound(struct BTTree *tree, CONST_APTR lowKey);
void bt_SwapNodePayload(struct BTNode *a, struct BTNode *b);

struct BTNode *bt_AVL_Insert(struct BTTree *tree, CONST_APTR key, CONST_APTR data);
void bt_AVL_Delete(struct BTTree *tree, struct BTNode *node);
struct BTNode *bt_AVL_Find(struct BTTree *tree, CONST_APTR key);

struct BTNode *bt_RB_Insert(struct BTTree *tree, CONST_APTR key, CONST_APTR data);
void bt_RB_Delete(struct BTTree *tree, struct BTNode *node);
struct BTNode *bt_RB_Find(struct BTTree *tree, CONST_APTR key);

#endif /* BTREE_PRIVATE_BT_INTERN_H */

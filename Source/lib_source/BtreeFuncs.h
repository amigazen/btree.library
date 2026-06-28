/*
 * SPDX-License-Identifier: BSD-2-Clause
 * Copyright 2026 amigazen project
 *
 * BtreeFuncs.h - LVO declarations for btree.library
 */

#ifndef BTREE_BTREEFUNCS_H
#define BTREE_BTREEFUNCS_H

#include "compiler.h"

#ifndef LIBRARIES_BTREE_H
#include <libraries/btree.h>
#endif

APTR __ASM__ __SAVE_DS__ CreateTree(
    __REG__(d0, ULONG type),
    __REG__(a0, const struct BTArgArray *argArray));

void __ASM__ __SAVE_DS__ DeleteTree(__REG__(a0, APTR tree));

APTR __ASM__ __SAVE_DS__ InsertTreeNode(
    __REG__(a0, APTR tree),
    __REG__(a1, CONST_APTR key),
    __REG__(a2, CONST_APTR data));

void __ASM__ __SAVE_DS__ DeleteTreeNode(
    __REG__(a0, APTR tree),
    __REG__(a1, APTR node));

APTR __ASM__ __SAVE_DS__ GetTreeNodeKey(
    __REG__(a0, CONST_APTR tree),
    __REG__(a1, CONST_APTR node));

APTR __ASM__ __SAVE_DS__ GetTreeNodeData(
    __REG__(a0, CONST_APTR tree),
    __REG__(a1, CONST_APTR node));

APTR __ASM__ __SAVE_DS__ SuccTreeNode(
    __REG__(a0, CONST_APTR tree),
    __REG__(a1, CONST_APTR node));

APTR __ASM__ __SAVE_DS__ PredTreeNode(
    __REG__(a0, CONST_APTR tree),
    __REG__(a1, CONST_APTR node));

APTR __ASM__ __SAVE_DS__ MinTreeNode(__REG__(a0, CONST_APTR tree));

APTR __ASM__ __SAVE_DS__ MaxTreeNode(__REG__(a0, CONST_APTR tree));

APTR __ASM__ __SAVE_DS__ FindTreeNodeByKey(
    __REG__(a0, CONST_APTR tree),
    __REG__(a1, CONST_APTR key));

APTR __ASM__ __SAVE_DS__ FindTreeNodeByData(
    __REG__(a0, CONST_APTR tree),
    __REG__(a1, CONST_APTR data));

ULONG __ASM__ __SAVE_DS__ ForTreeNodes(
    __REG__(a0, CONST_APTR tree),
    __REG__(a1, void (*nodeFunc)(APTR userData, CONST_APTR node)),
    __REG__(a2, CONST_APTR userData));

ULONG __ASM__ __SAVE_DS__ EnumTreeNodes(
    __REG__(a0, CONST_APTR tree),
    __REG__(a1, CONST_APTR lowKey),
    __REG__(a2, CONST_APTR highKey),
    __REG__(a3, LONG (*nodeFunc)(APTR userData, CONST_APTR node)),
    __REG__(a4, CONST_APTR userData));

ULONG __ASM__ __SAVE_DS__ GetTreeSize(__REG__(a0, CONST_APTR tree));

ULONG __ASM__ __SAVE_DS__ GetTreeHeight(__REG__(a0, CONST_APTR tree));

void __ASM__ __SAVE_DS__ FlushTree(__REG__(a0, APTR tree));

APTR __ASM__ __SAVE_DS__ SetTreeNodeData(
    __REG__(a0, CONST_APTR tree),
    __REG__(a1, APTR node),
    __REG__(a2, CONST_APTR newData));

#endif /* BTREE_BTREEFUNCS_H */

/*
 * SPDX-License-Identifier: BSD-2-Clause
 * Copyright 2026 amigazen project
 *
 * btree.h - public types for btree.library
 */

#ifndef LIBRARIES_BTREE_H
#define LIBRARIES_BTREE_H

#ifndef EXEC_TYPES_H
#include <exec/types.h>
#endif

#ifdef __GNUC__
  #ifdef __PPC__
    #pragma pack(2)
  #endif
#elif defined(__VBCC__)
  #pragma amiga-align
#endif

#define BTREENAME "btree.library"

struct BTArgArray
{
    APTR (*Alloc)(APTR userdata, ULONG size);
    void (*Free)(APTR userdata, APTR mem, ULONG size);
    LONG (*Compare)(APTR userdata, CONST_APTR keya, CONST_APTR keyb);
    void (*DestroyKey)(APTR userdata, APTR key);
    void (*DestroyData)(APTR userdata, APTR data);
    APTR UserData;
};

enum
{
    BT_DEFAULT,
    BT_AVL_TREE,
    BT_RED_BLACK_TREE
};

/*
 * Key and data pointers at the head of each node (matches internal layout).
 * Use only on the node handle passed to ForTreeNodes / EnumTreeNodes
 * callbacks.  Do not call GetTreeNodeKey or GetTreeNodeData from inside
 * those callbacks: re-entering the library via LVO on SAS/C nests __SAVE_DS__
 * frames and can exhaust the stack.
 */
#define BTNodeKey(node)   (((CONST_APTR *)(node))[0])
#define BTNodeData(node)  (((CONST_APTR *)(node))[1])

#ifdef __GNUC__
  #ifdef __PPC__
    #pragma pack()
  #endif
#elif defined(__VBCC__)
  #pragma default-align
#endif

#endif /* LIBRARIES_BTREE_H */

/*
 * SPDX-License-Identifier: BSD-2-Clause
 * Copyright 2026 amigazen project
 *
 * compiler.h - cross-compiler attributes for btree.library
 */

#ifndef BTREE_COMPILER_H
#define BTREE_COMPILER_H

#include <exec/types.h>
#include <clib/compiler-specific.h>

#ifndef BT_INITTABLE_DEFINED
#define BT_INITTABLE_DEFINED 1
struct InitTable
{
    ULONG it_LibSize;
    APTR *it_FuncTable;
    APTR  it_DataTable;
    APTR  it_InitFunc;
};
#endif

struct MyDataInit
{
    ULONG md_Init[19];
};

#endif /* BTREE_COMPILER_H */

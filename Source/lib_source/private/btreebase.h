/*
 * SPDX-License-Identifier: BSD-2-Clause
 * Copyright 2026 amigazen project
 *
 * btreebase.h - btree.library base structure (lib_source private)
 *
 * Quoted from StartUp.c / LibInit.c so the library build does not use
 * include:btree/btreebase.h.  Public copy: Source/include/btree/btreebase.h
 */

#ifndef BTREE_PRIVATE_BTREEBASE_H
#define BTREE_PRIVATE_BTREEBASE_H

#include <exec/types.h>
#include <dos/dos.h>
#include <exec/libraries.h>

struct BtreeBase
{
    struct Library        btb_LibNode;
    BPTR                  btb_SegList;
    struct ExecBase      *btb_SysBase;
};

#endif /* BTREE_PRIVATE_BTREEBASE_H */

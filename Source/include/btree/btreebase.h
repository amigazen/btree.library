/*
 * SPDX-License-Identifier: BSD-2-Clause
 * Copyright 2026 amigazen project
 *
 * btreebase.h - btree.library base structure (public, for include: install)
 */

#ifndef BTREE_BTREEBASE_H
#define BTREE_BTREEBASE_H

#include <exec/types.h>
#include <dos/dos.h>
#include <exec/libraries.h>

struct BtreeBase
{
    struct Library        btb_LibNode;
    BPTR                  btb_SegList;
    struct ExecBase      *btb_SysBase;
};

#endif /* BTREE_BTREEBASE_H */

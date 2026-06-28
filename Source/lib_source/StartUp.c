/*
 * SPDX-License-Identifier: BSD-2-Clause
 * Copyright 2026 amigazen project
 *
 * StartUp.c - LVO trap, function table, and InitLib for btree.library
 */

#define __USE_SYSBASE

#include <exec/types.h>
#include <exec/memory.h>
#include <exec/libraries.h>
#include <exec/execbase.h>
#include <exec/resident.h>
#include <exec/initializers.h>

#include <proto/exec.h>

#include "private/btreebase.h"
#include "private/bt_build.h"
#include "compiler.h"
#include "BtreeFuncs.h"

extern ULONG L_OpenLibs(struct BtreeBase *base);
extern void L_CloseLibs(void);

extern struct Resident ROMTag;
extern const char BT_LibName[];
extern const char BT_LibID[];
extern struct MyDataInit DataTab;

struct BtreeBase *BT_InternalBase = NULL;
struct ExecBase *SysBase = NULL;

LONG __ASM__ LibStart(void);
struct BtreeBase * __ASM__ __SAVE_DS__ InitLib(
    __REG__(a6, struct ExecBase *sysbase),
    __REG__(a0, BPTR seglist),
    __REG__(d0, struct BtreeBase *base));
struct BtreeBase * __ASM__ __SAVE_DS__ OpenLib(
    __REG__(a6, struct BtreeBase *base));
BPTR __ASM__ __SAVE_DS__ CloseLib(
    __REG__(a6, struct BtreeBase *base));
BPTR __ASM__ __SAVE_DS__ ExpungeLib(
    __REG__(a6, struct BtreeBase *base));
ULONG __ASM__ ExtFuncLib(void);

APTR FuncTab[];

/*
 * FuncTab order matches btree_lib.sfd / btree.fd (after Open/Close/Expunge/Ext).
 * Pragma offsets in pragmas/btree_pragmas.h are generated from the same sfd.
 */
struct InitTable InitTab = {
    (ULONG)sizeof(struct BtreeBase),
    (APTR *)FuncTab,
    (APTR)&DataTab,
    (APTR)InitLib
};

APTR FuncTab[] = {
    (APTR)OpenLib,
    (APTR)CloseLib,
    (APTR)ExpungeLib,
    (APTR)ExtFuncLib,
    (APTR)CreateTree,
    (APTR)DeleteTree,
    (APTR)InsertTreeNode,
    (APTR)DeleteTreeNode,
    (APTR)GetTreeNodeKey,
    (APTR)GetTreeNodeData,
    (APTR)SuccTreeNode,
    (APTR)PredTreeNode,
    (APTR)MinTreeNode,
    (APTR)MaxTreeNode,
    (APTR)FindTreeNodeByKey,
    (APTR)FindTreeNodeByData,
    (APTR)ForTreeNodes,
    (APTR)EnumTreeNodes,
    (APTR)GetTreeSize,
    (APTR)GetTreeHeight,
    (APTR)FlushTree,
    (APTR)SetTreeNodeData,
    (APTR)((LONG)-1)
};

LONG
__ASM__ LibStart(void)
{
    return -1;
}

struct BtreeBase *
__ASM__ __SAVE_DS__ InitLib(
    __REG__(a6, struct ExecBase *sysbase),
    __REG__(a0, BPTR seglist),
    __REG__(d0, struct BtreeBase *base))
{
    BT_InternalBase = base;

    base->btb_LibNode.lib_Node.ln_Type = NT_LIBRARY;
    base->btb_LibNode.lib_Flags = LIBF_SUMUSED | LIBF_CHANGED;
    base->btb_LibNode.lib_Version = BT_LIB_VERSION;
    base->btb_LibNode.lib_Revision = BT_LIB_REVISION;
    base->btb_LibNode.lib_IdString = (STRPTR)BT_LibID;

    base->btb_SysBase = sysbase;
    base->btb_SegList = seglist;

    if (L_OpenLibs(base) != 0) {
        return (struct BtreeBase *)NULL;
    }

    return base;
}

struct BtreeBase *
__ASM__ __SAVE_DS__ OpenLib(__REG__(a6, struct BtreeBase *base))
{
    BT_InternalBase = base;
    base->btb_LibNode.lib_OpenCnt++;
    base->btb_LibNode.lib_Flags &= ~LIBF_DELEXP;
    return base;
}

BPTR
__ASM__ __SAVE_DS__ CloseLib(__REG__(a6, struct BtreeBase *base))
{
    base->btb_LibNode.lib_OpenCnt--;

    if (base->btb_LibNode.lib_OpenCnt == 0) {
        if (base->btb_LibNode.lib_Flags & LIBF_DELEXP) {
            return ExpungeLib(base);
        }
    }

    return 0;
}

BPTR
__ASM__ __SAVE_DS__ ExpungeLib(__REG__(a6, struct BtreeBase *base))
{
    BPTR seg;

    if (base->btb_LibNode.lib_OpenCnt != 0) {
        base->btb_LibNode.lib_Flags |= LIBF_DELEXP;
        return 0;
    }

    seg = base->btb_SegList;

    L_CloseLibs();

    Remove(&base->btb_LibNode.lib_Node);
    FreeMem((APTR)((BYTE *)base - base->btb_LibNode.lib_NegSize),
        base->btb_LibNode.lib_NegSize + base->btb_LibNode.lib_PosSize);

    BT_InternalBase = NULL;

    return seg;
}

ULONG
__ASM__ ExtFuncLib(void)
{
    return 0;
}

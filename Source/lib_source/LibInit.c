/*
 * SPDX-License-Identifier: BSD-2-Clause
 * Copyright 2026 amigazen project
 *
 * LibInit.c - ROMTag, DataTab, L_OpenLibs for btree.library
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

#define BTLIBNAME "btree"
#define BTLIBVER  " 43.0 (24.6.2026)"

const char BT_LibName[] = BTLIBNAME ".library";
const char BT_LibID[]   = BTLIBNAME BTLIBVER;
const char BT_VerString[] = "\0$VER: " BTLIBNAME BTLIBVER;

extern struct ExecBase *SysBase;

ULONG __SAVE_DS__
L_OpenLibs(struct BtreeBase *base)
{
    SysBase = *((struct ExecBase **)4);
    base->btb_SysBase = SysBase;
    return 0;
}

VOID __SAVE_DS__
L_CloseLibs(VOID)
{
}

extern struct InitTable InitTab;
extern APTR EndResident;

struct Resident ROMTag = {
    RTC_MATCHWORD,
    &ROMTag,
    &EndResident,
    RTF_AUTOINIT,
    BT_LIB_VERSION,
    NT_LIBRARY,
    0,
    (APTR)BT_LibName,
    (APTR)BT_LibID,
    (APTR)&InitTab
};

APTR EndResident;

struct MyDataInit DataTab = {
    0xE000, 8,  NT_LIBRARY,
    0x80,   10, (ULONG)BT_LibName,
    0xE000, 14, LIBF_SUMUSED | LIBF_CHANGED,
    0xE000, 20, BT_LIB_VERSION,
    0xE000, 22, BT_LIB_REVISION,
    0x80,   24, (ULONG)BT_LibID,
    (ULONG)0
};

#ifdef __SASC
void __regargs __chkabort(void) { }
void __regargs _CXBRK(void)     { }
#endif

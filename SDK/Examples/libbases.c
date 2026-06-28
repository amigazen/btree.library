/*
 * SPDX-License-Identifier: BSD-2-Clause
 * Copyright 2026 amigazen project
 *
 * libbases.c - global library base pointers for proto/pragmas
 */

#include <exec/types.h>
#include <exec/libraries.h>
#include <exec/execbase.h>

extern struct ExecBase *SysBase;
struct Library *BtreeBase;

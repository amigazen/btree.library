/*
 * SPDX-License-Identifier: BSD-2-Clause
 * Copyright 2026 amigazen project
 *
 * BtreeDemo.c - btree.library API demonstration
 *
 * Exercises AVL and red/black trees, insertion, lookup, traversal, range
 * enumeration, predecessor/successor, and node lifecycle callbacks.
 *
 * Usage:  BtreeDemo
 */

#include <exec/types.h>
#include <exec/libraries.h>
#include <exec/memory.h>

#include <btree/btree.h>
#include <proto/exec.h>
#include <proto/btree.h>
#include <clib/compiler-specific.h>

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

extern struct Library *BtreeBase;
extern struct ExecBase *SysBase;

static ULONG g_passCount;
static ULONG g_failCount;

static void DemoPass(CONST_STRPTR name)
{
    g_passCount++;
    printf("  [PASS] %s\n", name);
}

static void DemoFail(CONST_STRPTR name)
{
    g_failCount++;
    printf("  [FAIL] %s\n", name);
}

static void DemoSection(CONST_STRPTR title)
{
    printf("\n== %s ==\n", title);
}

static void DemoDebugPtr(CONST_STRPTR label, APTR ptr)
{
    printf("    dbg %s = %08lx\n", label, (ULONG)ptr);
}

static void DemoDebugULong(CONST_STRPTR label, ULONG value)
{
    printf("    dbg %s = %lu\n", label, value);
}

static APTR __STDARGS__ DemoAlloc(APTR userData, ULONG size)
{
    APTR result;

    printf("    dbg DemoAlloc(userData=%08lx size=%lu)\n",
        (ULONG)userData, size);
    result = AllocVec(size, MEMF_ANY | MEMF_CLEAR);
    printf("    dbg DemoAlloc -> %08lx\n", (ULONG)result);
    return result;
}

static void __STDARGS__ DemoFree(APTR userData, APTR ptr, ULONG size)
{
    printf("    dbg DemoFree(userData=%08lx ptr=%08lx size=%lu)\n",
        (ULONG)userData, (ULONG)ptr, size);
    if (ptr != NULL) {
        FreeVec(ptr);
    }
}

static LONG __STDARGS__ DemoCompare(APTR userData, CONST_APTR key1, CONST_APTR key2)
{
    LONG *val1;
    LONG *val2;
    LONG result;

    val1 = (LONG *)key1;
    val2 = (LONG *)key2;
    if (val1 == NULL || val2 == NULL) {
        printf("    dbg DemoCompare: NULL key\n");
        return 0;
    }
    if (*val1 < *val2) {
        result = -1;
    } else if (*val1 > *val2) {
        result = 1;
    } else {
        result = 0;
    }
    printf("    dbg DemoCompare(%ld,%ld) -> %ld\n", *val1, *val2, result);
    return result;
}

static void __STDARGS__ DemoDestroyKey(APTR userData, APTR ptr)
{
    printf("    dbg DemoDestroyKey(ptr=%08lx)\n", (ULONG)ptr);
    if (ptr != NULL) {
        FreeVec(ptr);
    }
}

static void __STDARGS__ DemoDestroyData(APTR userData, APTR ptr)
{
    printf("    dbg DemoDestroyData(ptr=%08lx)\n", (ULONG)ptr);
    if (ptr != NULL) {
        FreeVec(ptr);
    }
}

static void __STDARGS__ DemoPrintNode(APTR userData, CONST_APTR node)
{
    LONG *key;
    char *data;

    key = (LONG *)BTNodeKey(node);
    data = (char *)BTNodeData(node);
    if (key != NULL) {
        printf("    key=%ld data='%s'\n", *key, data != NULL ? data : "");
    } else {
        printf("    dbg ForTreeNodes: node %08lx has NULL key\n",
            (ULONG)node);
    }
}

static LONG __STDARGS__ DemoRangeNode(APTR userData, CONST_APTR node)
{
    DemoPrintNode(userData, node);
    return 1;
}

static void DemoInitArgs(struct BTArgArray *args)
{
    if (args == NULL) {
        printf("    dbg DemoInitArgs: args is NULL\n");
        return;
    }

    args->Alloc = DemoAlloc;
    args->Free = DemoFree;
    args->Compare = DemoCompare;
    args->DestroyKey = DemoDestroyKey;
    args->DestroyData = DemoDestroyData;
    args->UserData = NULL;
}

static void DemoDumpArgs(CONST_STRPTR label, const struct BTArgArray *args)
{
    printf("  dump %s:\n", label);
    if (args == NULL) {
        printf("    args pointer is NULL\n");
        return;
    }
    DemoDebugPtr("args", (APTR)args);
    DemoDebugULong("sizeof(BTArgArray)", (ULONG)sizeof(struct BTArgArray));
    DemoDebugPtr("Alloc", (APTR)args->Alloc);
    DemoDebugPtr("Free", (APTR)args->Free);
    DemoDebugPtr("Compare", (APTR)args->Compare);
    DemoDebugPtr("DestroyKey", (APTR)args->DestroyKey);
    DemoDebugPtr("DestroyData", (APTR)args->DestroyData);
    DemoDebugPtr("UserData", args->UserData);
}

static void DemoExplainCreateTreeFailure(ULONG type, const struct BTArgArray *args)
{
    APTR probe;

    printf("  CreateTree failure analysis:\n");
    DemoDebugULong("requested type", type);
    if (type == BT_DEFAULT) {
        printf("    type BT_DEFAULT maps to BT_AVL_TREE inside library\n");
    } else if (type == BT_AVL_TREE) {
        printf("    type is BT_AVL_TREE\n");
    } else if (type == BT_RED_BLACK_TREE) {
        printf("    type is BT_RED_BLACK_TREE\n");
    } else {
        printf("    type is UNRECOGNIZED (library rejects unknown types)\n");
    }

    if (args == NULL) {
        printf("    argArray is NULL\n");
        return;
    }
    if (args->Alloc == NULL) {
        printf("    argArray->Alloc is NULL\n");
    }
    if (args->Free == NULL) {
        printf("    argArray->Free is NULL\n");
    }
    if (args->Compare == NULL) {
        printf("    argArray->Compare is NULL\n");
    }

    printf("  probing local AllocVec (bypass library):\n");
    DemoDebugPtr("SysBase", (APTR)SysBase);
    probe = AllocVec(32, MEMF_ANY | MEMF_CLEAR);
    DemoDebugPtr("AllocVec(32)", probe);
    if (probe == NULL) {
        printf("    local AllocVec failed - SysBase or memory problem\n");
    } else {
        FreeVec(probe);
        printf("    local AllocVec ok - failure is likely libcall/args marshalling\n");
    }

    if (args->Alloc != NULL) {
        printf("  probing callback Alloc via BTArgArray:\n");
        probe = args->Alloc(args->UserData, 32);
        DemoDebugPtr("args->Alloc(32)", probe);
        if (probe != NULL && args->Free != NULL) {
            args->Free(args->UserData, probe, 32);
        }
    }
}

static CONST_STRPTR DemoTreeTypeName(ULONG treeType)
{
    if (treeType == BT_AVL_TREE) {
        return "BT_AVL_TREE";
    }
    if (treeType == BT_RED_BLACK_TREE) {
        return "BT_RED_BLACK_TREE";
    }
    if (treeType == BT_DEFAULT) {
        return "BT_DEFAULT";
    }
    return "unknown";
}

static APTR DemoCreateTreeChecked(CONST_STRPTR label, ULONG treeType,
    const struct BTArgArray *args)
{
    APTR tree;

    printf("  step CreateTree %s:\n", label);
    DemoDebugULong("treeType", treeType);
    DemoDumpArgs("BTArgArray before CreateTree", args);

    tree = CreateTree(treeType, args);
    DemoDebugPtr("CreateTree result", tree);

    if (tree == NULL) {
        DemoFail(label);
        DemoExplainCreateTreeFailure(treeType, args);
    } else {
        DemoPass(label);
    }
    return tree;
}

static APTR DemoInsertLong(APTR tree, LONG value)
{
    LONG *key;
    char *data;
    APTR node;

    printf("  step InsertTreeNode key=%ld:\n", value);

    key = (LONG *)AllocVec(sizeof(LONG), MEMF_ANY);
    data = (char *)AllocVec(24, MEMF_ANY);
    DemoDebugPtr("local key", key);
    DemoDebugPtr("local data", data);
    if (key == NULL || data == NULL) {
        if (key != NULL) {
            FreeVec(key);
        }
        if (data != NULL) {
            FreeVec(data);
        }
        printf("    local AllocVec for insert failed\n");
        return NULL;
    }
    *key = value;
    sprintf(data, "item_%ld", value);

    node = InsertTreeNode(tree, key, data);
    DemoDebugPtr("InsertTreeNode result", node);
    return node;
}

static void DemoTreeBasics(APTR tree, ULONG treeType)
{
    APTR node;
    APTR found;
    APTR minNode;
    APTR maxNode;
    APTR succ;
    APTR pred;
    LONG searchKey;
    LONG lowKey;
    LONG highKey;
    ULONG count;
    ULONG height;
    ULONG size;
    char *oldData;
    char *newData;
    char *dataPtr;

    DemoSection(DemoTreeTypeName(treeType));
    DemoDebugPtr("tree handle", tree);

    node = DemoInsertLong(tree, 50);
    if (node != NULL) {
        DemoPass("InsertTreeNode root");
    } else {
        DemoFail("InsertTreeNode root");
    }

    DemoInsertLong(tree, 25);
    DemoInsertLong(tree, 75);
    DemoInsertLong(tree, 10);
    DemoInsertLong(tree, 30);
    DemoInsertLong(tree, 60);
    DemoInsertLong(tree, 90);

    printf("  step GetTreeSize / GetTreeHeight:\n");
    size = GetTreeSize(tree);
    height = GetTreeHeight(tree);
    printf("    size=%lu height=%lu\n", size, height);
    if (size == 7) {
        DemoPass("GetTreeSize");
    } else {
        DemoFail("GetTreeSize");
    }
    if (height > 0) {
        DemoPass("GetTreeHeight");
    } else {
        DemoFail("GetTreeHeight");
    }

    searchKey = 30;
    printf("  step FindTreeNodeByKey key=%ld:\n", searchKey);
    found = FindTreeNodeByKey(tree, &searchKey);
    DemoDebugPtr("FindTreeNodeByKey result", found);
    if (found != NULL) {
        DemoPass("FindTreeNodeByKey");
    } else {
        DemoFail("FindTreeNodeByKey");
    }

    if (found != NULL) {
        printf("  step FindTreeNodeByData:\n");
        dataPtr = (char *)GetTreeNodeData(tree, found);
        DemoDebugPtr("GetTreeNodeData", dataPtr);
        found = FindTreeNodeByData(tree, dataPtr);
        DemoDebugPtr("FindTreeNodeByData result", found);
        if (found != NULL) {
            DemoPass("FindTreeNodeByData");
        } else {
            DemoFail("FindTreeNodeByData");
        }
    }

    printf("  step MinTreeNode / MaxTreeNode:\n");
    minNode = MinTreeNode(tree);
    maxNode = MaxTreeNode(tree);
    DemoDebugPtr("MinTreeNode", minNode);
    DemoDebugPtr("MaxTreeNode", maxNode);
    if (minNode != NULL && maxNode != NULL) {
        printf("    min=%ld max=%ld\n",
            *(LONG *)GetTreeNodeKey(tree, minNode),
            *(LONG *)GetTreeNodeKey(tree, maxNode));
        DemoPass("MinTreeNode / MaxTreeNode");
    } else {
        DemoFail("MinTreeNode / MaxTreeNode");
    }

    if (found != NULL) {
        printf("  step PredTreeNode / SuccTreeNode around key=%ld:\n", searchKey);
        succ = SuccTreeNode(tree, found);
        pred = PredTreeNode(tree, found);
        DemoDebugPtr("PredTreeNode", pred);
        DemoDebugPtr("SuccTreeNode", succ);
        if (succ != NULL && pred != NULL) {
            printf("    pred=%ld node=%ld succ=%ld\n",
                *(LONG *)GetTreeNodeKey(tree, pred),
                searchKey,
                *(LONG *)GetTreeNodeKey(tree, succ));
            DemoPass("PredTreeNode / SuccTreeNode");
        } else {
            DemoFail("PredTreeNode / SuccTreeNode");
        }

        printf("  step SetTreeNodeData:\n");
        newData = (char *)AllocVec(24, MEMF_ANY);
        DemoDebugPtr("newData", newData);
        if (newData != NULL) {
            sprintf(newData, "changed_%ld", searchKey);
            oldData = (char *)SetTreeNodeData(tree, found, newData);
            DemoDebugPtr("SetTreeNodeData oldData", oldData);
            if (oldData != NULL) {
                FreeVec(oldData);
            }
            DemoPass("SetTreeNodeData");
        } else {
            DemoFail("SetTreeNodeData");
        }
    }

    printf("  step ForTreeNodes:\n");
    count = ForTreeNodes(tree, DemoPrintNode, NULL);
    DemoDebugULong("ForTreeNodes count", count);
    if (count == size) {
        DemoPass("ForTreeNodes");
    } else {
        DemoFail("ForTreeNodes");
    }

    lowKey = 20;
    highKey = 70;
    printf("  step EnumTreeNodes %ld..%ld:\n", lowKey, highKey);
    count = EnumTreeNodes(tree, &lowKey, &highKey, DemoRangeNode, NULL);
    DemoDebugULong("EnumTreeNodes count", count);
    if (count > 0) {
        DemoPass("EnumTreeNodes");
    } else {
        DemoFail("EnumTreeNodes");
    }

    searchKey = 60;
    printf("  step DeleteTreeNode key=%ld:\n", searchKey);
    found = FindTreeNodeByKey(tree, &searchKey);
    DemoDebugPtr("node to delete", found);
    if (found != NULL) {
        DeleteTreeNode(tree, found);
        found = FindTreeNodeByKey(tree, &searchKey);
        DemoDebugPtr("after delete", found);
        if (found == NULL) {
            DemoPass("DeleteTreeNode");
        } else {
            DemoFail("DeleteTreeNode");
        }
    } else {
        DemoFail("DeleteTreeNode");
    }

    printf("  step FlushTree:\n");
    FlushTree(tree);
    size = GetTreeSize(tree);
    DemoDebugULong("size after FlushTree", size);
    if (size == 0) {
        DemoPass("FlushTree");
    } else {
        DemoFail("FlushTree");
    }
}

void main(long argc, char **argv)
{
    struct BTArgArray args;
    APTR avlTree;
    APTR rbTree;
    APTR defaultTree;

    g_passCount = 0;
    g_failCount = 0;

    printf("btree.library demonstration\n");
    printf("=========================\n");

    DemoSection("startup");
    DemoDebugPtr("SysBase", (APTR)SysBase);
    DemoDebugPtr("BtreeBase (before open)", BtreeBase);

    BtreeBase = OpenLibrary(BTREE_LIBRARY_NAME, 53);
    if (BtreeBase == NULL) {
        printf("FATAL: cannot open %s (version 53)\n", BTREE_LIBRARY_NAME);
        exit(20);
    }
    printf("Opened %s v%ld.%ld\n",
        BTREE_LIBRARY_NAME,
        BtreeBase->lib_Version,
        BtreeBase->lib_Revision);
    DemoDebugPtr("BtreeBase (after open)", BtreeBase);

    DemoInitArgs(&args);
    DemoDumpArgs("BTArgArray after init", &args);

    avlTree = DemoCreateTreeChecked("CreateTree AVL", BT_AVL_TREE, &args);
    if (avlTree != NULL) {
        DemoTreeBasics(avlTree, BT_AVL_TREE);
        printf("  step DeleteTree AVL:\n");
        DeleteTree(avlTree);
        DemoPass("DeleteTree AVL");
    }

    rbTree = DemoCreateTreeChecked("CreateTree red/black",
        BT_RED_BLACK_TREE, &args);
    if (rbTree != NULL) {
        DemoTreeBasics(rbTree, BT_RED_BLACK_TREE);
        printf("  step DeleteTree red/black:\n");
        DeleteTree(rbTree);
        DemoPass("DeleteTree red/black");
    }

    defaultTree = DemoCreateTreeChecked("CreateTree default",
        BT_DEFAULT, &args);
    if (defaultTree != NULL) {
        DemoTreeBasics(defaultTree, BT_DEFAULT);
        printf("  step DeleteTree default:\n");
        DeleteTree(defaultTree);
        DemoPass("DeleteTree default");
    }

    printf("  step CloseLibrary:\n");
    CloseLibrary(BtreeBase);
    BtreeBase = NULL;
    DemoDebugPtr("BtreeBase (after close)", BtreeBase);

    printf("\nResults: %lu passed, %lu failed\n", g_passCount, g_failCount);
    if (g_failCount == 0) {
        exit(0);
    }
    exit(1);
}

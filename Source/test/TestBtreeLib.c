/*
 * SPDX-License-Identifier: BSD-2-Clause
 * Copyright 2026 amigazen project
 *
 * TestBtreeLib.c - test program for btree.library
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

struct Library *BtreeBase = NULL;

static APTR __STDARGS__ test_alloc(APTR userData, ULONG size)
{
    return AllocVec(size, MEMF_ANY | MEMF_CLEAR);
}

static void __STDARGS__ test_free(APTR userData, APTR ptr, ULONG size)
{
    if (ptr != NULL) {
        FreeVec(ptr);
    }
}

static LONG __STDARGS__ test_compare(APTR userData, CONST_APTR key1, CONST_APTR key2)
{
    LONG *val1;
    LONG *val2;

    val1 = (LONG *)key1;
    val2 = (LONG *)key2;
    if (*val1 < *val2) {
        return -1;
    }
    if (*val1 > *val2) {
        return 1;
    }
    return 0;
}

static void __STDARGS__ test_destroy_key(APTR userData, APTR ptr)
{
    if (ptr != NULL) {
        FreeVec(ptr);
    }
}

static void __STDARGS__ test_destroy_data(APTR userData, APTR ptr)
{
    if (ptr != NULL) {
        FreeVec(ptr);
    }
}

static void __STDARGS__ test_node_func(APTR userData, CONST_APTR node)
{
    LONG *key;
    char *data;

    key = (LONG *)BTNodeKey(node);
    data = (char *)BTNodeData(node);
    printf("Node: key=%ld, data='%s'\n", *key, data != NULL ? data : "NULL");
}

static LONG __STDARGS__ test_range_func(APTR userData, CONST_APTR node)
{
    LONG *key;
    char *data;

    key = (LONG *)BTNodeKey(node);
    data = (char *)BTNodeData(node);
    printf("Range Node: key=%ld, data='%s'\n", *key, data != NULL ? data : "NULL");
    return 1;
}

void main(long argc, char **argv)
{
    struct BTArgArray args;
    APTR tree;
    APTR node;
    APTR found;
    APTR minNode;
    APTR maxNode;
    APTR succ;
    APTR pred;
    LONG searchKey;
    LONG lowKey;
    LONG highKey;
    LONG i;
    LONG *key;
    char *data;
    char *newData;
    char *oldData;
    ULONG count;

    BtreeBase = OpenLibrary(BTREE_LIBRARY_NAME, 53);
    if (BtreeBase == NULL) {
        printf("Failed to open btree.library\n");
        exit(20);
    }

    args.Alloc = test_alloc;
    args.Free = test_free;
    args.Compare = test_compare;
    args.DestroyKey = test_destroy_key;
    args.DestroyData = test_destroy_data;
    args.UserData = NULL;

    tree = CreateTree(BT_AVL_TREE, &args);
    if (tree == NULL) {
        printf("CreateTree failed\n");
        CloseLibrary(BtreeBase);
        exit(1);
    }

    for (i = 0; i < 10; i++) {
        key = (LONG *)AllocVec(sizeof(LONG), MEMF_ANY);
        data = (char *)AllocVec(32, MEMF_ANY);
        *key = i * 10;
        sprintf(data, "Data_%ld", i);
        node = InsertTreeNode(tree, key, data);
        if (node == NULL) {
            printf("Insert failed for key %ld\n", *key);
        }
    }

    printf("size=%lu height=%lu\n", GetTreeSize(tree), GetTreeHeight(tree));

    count = ForTreeNodes(tree, test_node_func, NULL);
    printf("visited %lu nodes\n", count);

    lowKey = 20;
    highKey = 60;
    count = EnumTreeNodes(tree, &lowKey, &highKey, test_range_func, NULL);
    printf("range count %lu\n", count);

    searchKey = 50;
    found = FindTreeNodeByKey(tree, &searchKey);
    if (found != NULL) {
        data = (char *)GetTreeNodeData(tree, found);
        printf("found key %ld: %s\n", searchKey, data);

        succ = SuccTreeNode(tree, found);
        pred = PredTreeNode(tree, found);
        if (succ != NULL) {
            printf("succ=%ld\n", *(LONG *)GetTreeNodeKey(tree, succ));
        }
        if (pred != NULL) {
            printf("pred=%ld\n", *(LONG *)GetTreeNodeKey(tree, pred));
        }

        newData = (char *)AllocVec(32, MEMF_ANY);
        sprintf(newData, "Modified_%ld", searchKey);
        oldData = (char *)SetTreeNodeData(tree, found, newData);
        if (oldData != NULL) {
            FreeVec(oldData);
        }

        DeleteTreeNode(tree, found);
        found = FindTreeNodeByKey(tree, &searchKey);
        if (found == NULL) {
            printf("delete ok\n");
        }
    }

    minNode = MinTreeNode(tree);
    maxNode = MaxTreeNode(tree);
    if (minNode != NULL && maxNode != NULL) {
        printf("min=%ld max=%ld\n",
            *(LONG *)GetTreeNodeKey(tree, minNode),
            *(LONG *)GetTreeNodeKey(tree, maxNode));
    }

    printf("final size=%lu\n", GetTreeSize(tree));
    DeleteTree(tree);
    CloseLibrary(BtreeBase);
    exit(0);
}

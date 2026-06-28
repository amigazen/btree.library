# btree.library

This is **btree.library**, a balanced binary tree shared library for AmigaOS 3.1+.  
It provides AVL and red/black trees behind a compact, Amiga-native C API so
applications can store and search ordered key/value pairs without embedding their
own tree logic or pulling in a heavy third-party container library.

Callers supply memory management and comparison through a `BTArgArray` callback
table; the library owns tree structure, balancing, and traversal.  Keys and data
remain caller-owned pointers — the tree never copies payload unless your callbacks do.

## [amigazen project](http://www.amigazen.com)

*A web, suddenly*

*Forty years meditation*

*Minds awaken, free*

**amigazen project** is using modern software development tools and methods to update and rerelease classic Amiga open source software. Projects include a new AWeb, a new Amiga Python 2, and the ToolKit project — a universal SDK for Amiga development. All *amigazen project* releases are guaranteed to build against the ToolKit standard so that anyone can download and begin contributing straightaway without having to tailor the toolchain for their own setup.

btree.library is an original work of the amigazen project, available under the BSD 2-Clause License (see the SPDX headers in each source file).

The amigazen project philosophy is based on openness:

*Open* to anyone and everyone — *Open* source and free for all — *Open* your mind and create!

PRs for all projects are gratefully received at [GitHub](https://github.com/amigazen/). While the focus now is on classic 68k software, it is intended that all amigazen project releases can be ported to other Amiga-like systems including AROS and MorphOS where feasible.

## About btree.library

btree.library is a **standalone ordered-map / set container** for AmigaOS 3.
It implements self-balancing binary search trees (AVL or red/black) with the same
public ABI as AmigaOS 4 `btree.library`.

The library does **not** allocate keys or data on your behalf beyond tree nodes.
You pass pointers into `InsertTreeNode()`; optional `DestroyKey` / `DestroyData`
hooks run when nodes are removed or the tree is deleted.

Bootstrap is minimal:

```c
BtreeBase = OpenLibrary(BTREENAME, 53);
```

No other libraries are required at open time.  Applications that use `AllocVec`
for keys and data need `exec.library` (always present) via normal NDK headers.

## Why a shared tree library?

Hand-rolled binary trees are easy to get wrong — especially rebalancing on
delete, predecessor/successor walks, and range scans.  Centralising that logic
in one tested `.library` keeps application code small and gives a stable LVO
surface for tools, databases, and preference indexes.

| Goal | How btree.library addresses it |
|------|--------------------------------|
| **Correct balancing** | AVL or red/black; caller picks at `CreateTree()` |
| **Amiga-native API** | Opaque tree/node handles, SFD/LVO stability, SAS/C pragmas |
| **Flexible storage** | Caller-owned keys/data via `BTArgArray` callbacks |
| **Reuse** | One implementation for indexes, sorted lists, and lookup tables |
| **Testability** | `TestBtreeLib` smoke harness and `BtreeDemo` full API exercise |

## Tree types

| Constant | Value | Behaviour |
|----------|-------|-----------|
| `BT_DEFAULT` | 0 | Same as `BT_AVL_TREE` inside the library |
| `BT_AVL_TREE` | 1 | AVL balancing (strict height invariant) |
| `BT_RED_BLACK_TREE` | 2 | Red/black balancing |

## API overview

Public LVOs follow Amiga shared-library conventions: opaque `APTR` handles for
trees and nodes, callback-driven allocation, and `#pragma libcall` offsets
generated from `SDK/SFD/btree_lib.sfd`.

| Area | LVOs | Purpose |
|------|------|---------|
| Lifecycle | `CreateTree`, `DeleteTree`, `FlushTree` | Create/destroy trees; clear all nodes |
| Mutation | `InsertTreeNode`, `DeleteTreeNode`, `SetTreeNodeData` | Add, remove, update payload |
| Lookup | `FindTreeNodeByKey`, `FindTreeNodeByData` | Search by key or data pointer |
| Order | `MinTreeNode`, `MaxTreeNode`, `SuccTreeNode`, `PredTreeNode` | Sorted navigation |
| Accessors | `GetTreeNodeKey`, `GetTreeNodeData` | Read key/data from a node handle |
| Traversal | `ForTreeNodes`, `EnumTreeNodes` | Inorder walk; keyed range enumeration |
| Metrics | `GetTreeSize`, `GetTreeHeight` | Node count and tree height |

Append new functions at the **end** of `FuncTab[]` in `StartUp.c` and regenerate
pragma headers from the SFD when the API changes.

### Typical flow

```c
#include <btree/btree.h>
#include <proto/btree.h>

struct BTArgArray args;

BtreeBase = OpenLibrary(BTREENAME, 53);

args.Alloc       = my_alloc;      /* APTR  (*)(APTR userdata, ULONG size) */
args.Free        = my_free;
args.Compare     = my_compare;    /* LONG  (*)(APTR, CONST_APTR, CONST_APTR) */
args.DestroyKey  = my_destroy_key;
args.DestroyData = my_destroy_data;
args.UserData    = NULL;

tree = CreateTree(BT_AVL_TREE, &args);
node = InsertTreeNode(tree, key_ptr, data_ptr);

found = FindTreeNodeByKey(tree, search_key_ptr);
size  = GetTreeSize(tree);

ForTreeNodes(tree, my_node_callback, NULL);

DeleteTreeNode(tree, node);
DeleteTree(tree);
CloseLibrary(BtreeBase);
```

### Callback conventions

- Mark application callbacks with `__STDARGS__` (SAS/C) when passed in `BTArgArray`.
- **`ForTreeNodes` / `EnumTreeNodes`:** use the `BTNodeKey(node)` and
  `BTNodeData(node)` macros on the node handle passed to your callback.
  Do **not** call `GetTreeNodeKey()` or `GetTreeNodeData()` from inside those
  callbacks on SAS/C — re-entering the library via LVO while already inside an
  LVO nests `__SAVE_DS__` frames and can exhaust the stack.

### Range enumeration

`EnumTreeNodes(tree, lowKey, highKey, nodeFunc, userData)` visits nodes whose
keys fall in `[lowKey, highKey]` according to your `Compare` callback.  Return
`0` from `nodeFunc` to stop early; return non-zero to continue.

## Build

From `Source/lib_source/` on Amiga (SAS/C + smake, ToolKit standard):

```text
cd Source/lib_source
smake
smake install
smake headers
```

| Target | Action |
|--------|--------|
| `smake` | Build `btree.library` |
| `smake install` | Copy to `LIBS:btree.library` and flush |
| `smake headers` | Install SDK headers to `SDK:Include_H/` |
| `smake rebuild` | Clean and relink |


Smoke test:

```text
cd Source/test_prg
smake
TestBtreeLib
```

Full API demonstration (AVL, red/black, and default tree types):

```text
cd SDK/Examples
smake
BtreeDemo
```

Install `btree.library` to `LIBS:` and run `smake headers` (or copy
`SDK/Include_H/*` to `include:`) before building client programs.

## Layout

```text
github/btree/
├── README.md
├── Source/
│   ├── lib_source/     library implementation (StartUp, LibInit, BtreeFuncs, btree_*.c)
│   ├── include/        NDK-style headers installed by smake headers
│   ├── fd/             btree.fd
│   └── test_prg/       TestBtreeLib (smoke test)
└── SDK/
    ├── SFD/btree_lib.sfd
    ├── Include_H/      installable headers (proto, pragmas, inline, …)
    ├── Examples/       BtreeDemo
    └── Doc/btree-sdk.md
```

## ABI rules

1. `#pragma libcall` offsets match `SDK/SFD/btree_lib.sfd` (`==bias 30`; first
   public entry `CreateTree` at `0x1E`).  Regenerate `pragmas/btree_pragmas.h`
   from the SFD when the API changes.
2. Keep `FuncTab[]` in `StartUp.c` in the same order as the SFD / `.fd` file
   (after Open/Close/Expunge/Ext).
3. Client code declares the library base as `BtreeBase` (matches generated
   pragmas and `proto/btree.h`).

## Prerequisites / dependencies

Building btree.library requires:

- AmigaOS 3.2 target
- NDK 3.2 headers on `include:`
- SAS/C + smake + slink (ToolKit standard)

Runtime requirements for applications:

- `btree.library` in `LIBS:` (version 53+)
- Public headers from `SDK/Include_H/` or `smake headers`

## Contact

- At GitHub https://github.com/amigazen/btree.library
- On the web at http://www.amigazen.com/toolkit/ (Amiga browser compatible)
- Or email toolkit@amigazen.com

## Acknowledgements

The public API and ABI follow the AmigaOS 4 `btree.library` interface d

*Amiga* is a trademark of **Amiga Inc**.

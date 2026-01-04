# INDEXED FILE SYSTEM ARCHITECTURE
# Visual Diagrams and Data Flow

## 1. OVERALL SYSTEM ARCHITECTURE

```
┌─────────────────────────────────────────────────────────────┐
│                    USER INTERFACE (Console)                  │
│  Menu-driven CLI for all file system operations             │
└────────────────────────┬────────────────────────────────────┘
                         │
                         ▼
┌─────────────────────────────────────────────────────────────┐
│              INDEXED FILE SYSTEM CLASS                       │
│  ┌─────────────────────────────────────────────────────┐   │
│  │  File Operations                                     │   │
│  │  - Create, Delete, Read, Write, Truncate           │   │
│  └─────────────────────────────────────────────────────┘   │
│  ┌─────────────────────────────────────────────────────┐   │
│  │  Directory Operations                                │   │
│  │  - Create, Delete, List                             │   │
│  └─────────────────────────────────────────────────────┘   │
│  ┌─────────────────────────────────────────────────────┐   │
│  │  Block Management                                    │   │
│  │  - Allocate, Free, Bitmap tracking                  │   │
│  └─────────────────────────────────────────────────────┘   │
└────────────────────────┬────────────────────────────────────┘
                         │
                         ▼
┌─────────────────────────────────────────────────────────────┐
│              LOW-LEVEL BLOCK I/O LAYER                       │
│  ┌──────────────┐  ┌──────────────┐  ┌─────────────────┐  │
│  │  ReadBlock   │  │  WriteBlock  │  │  Encryption     │  │
│  │  (from disk) │  │  (to disk)   │  │  (XOR cipher)   │  │
│  └──────────────┘  └──────────────┘  └─────────────────┘  │
└────────────────────────┬────────────────────────────────────┘
                         │
                         ▼
┌─────────────────────────────────────────────────────────────┐
│              VIRTUAL DISK (virtual_disk.img)                 │
│  64 MB file on host OS file system                          │
└─────────────────────────────────────────────────────────────┘
```

## 2. DISK BLOCK LAYOUT

```
┌──────────────────────────────────────────────────────────────┐
│  Block 0: SUPERBLOCK                                         │
│  ┌────────────────────────────────────────────────────────┐ │
│  │ Signature: "IDXFS1.0"                                  │ │
│  │ Block Size: 1024 bytes                                 │ │
│  │ Total Blocks: 65536                                    │ │
│  │ Free Blocks: (dynamic)                                 │ │
│  │ Root Dir Block: 1                                      │ │
│  │ Max File Blocks: 128                                   │ │
│  │ Configuration parameters...                            │ │
│  └────────────────────────────────────────────────────────┘ │
├──────────────────────────────────────────────────────────────┤
│  Block 1: ROOT DIRECTORY                                     │
│  ┌────────────────────────────────────────────────────────┐ │
│  │ Entry 0: [name="file1.txt", size=100, index=10, ...]  │ │
│  │ Entry 1: [name="dir1", isDir=true, index=20, ...]     │ │
│  │ Entry 2: [name="file2.txt", size=500, index=11, ...]  │ │
│  │ ...                                                     │ │
│  │ Entry N: (up to 128 entries)                          │ │
│  └────────────────────────────────────────────────────────┘ │
├──────────────────────────────────────────────────────────────┤
│  Block 2-9: RESERVED                                         │
├──────────────────────────────────────────────────────────────┤
│  Block 10: INDEX BLOCK (for file1.txt)                      │
│  ┌────────────────────────────────────────────────────────┐ │
│  │ blockPointers[0] = 100   → Data block 1               │ │
│  │ blockPointers[1] = 101   → Data block 2               │ │
│  │ blockPointers[2] = -1    → Unused                     │ │
│  │ ...                                                     │ │
│  │ blockPointers[255] = -1  → Unused                     │ │
│  └────────────────────────────────────────────────────────┘ │
├──────────────────────────────────────────────────────────────┤
│  Block 11: INDEX BLOCK (for file2.txt)                      │
│  ...                                                         │
├──────────────────────────────────────────────────────────────┤
│  Block 20: SUBDIRECTORY (dir1)                               │
│  ┌────────────────────────────────────────────────────────┐ │
│  │ Entry 0: [subfile entries...]                          │ │
│  └────────────────────────────────────────────────────────┘ │
├──────────────────────────────────────────────────────────────┤
│  Block 100-101: DATA BLOCKS (file1.txt content)             │
│  ┌────────────────────────────────────────────────────────┐ │
│  │ Actual file data...                                    │ │
│  └────────────────────────────────────────────────────────┘ │
├──────────────────────────────────────────────────────────────┤
│  Block 102+: FREE BLOCKS                                     │
└──────────────────────────────────────────────────────────────┘
```

## 3. FILE CREATION WORKFLOW

```
User: Create "test.txt"
         │
         ▼
    ┌─────────────────────┐
    │ Check if name valid │
    └─────────┬───────────┘
              │
              ▼
    ┌──────────────────────┐
    │ Load root directory  │
    └─────────┬────────────┘
              │
              ▼
    ┌──────────────────────┐
    │ Check if exists      │──── Yes ──→ ERROR: File exists
    └─────────┬────────────┘
              │ No
              ▼
    ┌──────────────────────┐
    │ Allocate index block │──── Fail ──→ ERROR: No space
    └─────────┬────────────┘
              │ Success
              ▼
    ┌──────────────────────┐
    │ Initialize index     │
    │ (all pointers = -1)  │
    └─────────┬────────────┘
              │
              ▼
    ┌──────────────────────┐
    │ Create dir entry     │
    │ - name: "test.txt"   │
    │ - size: 0            │
    │ - index: block#      │
    └─────────┬────────────┘
              │
              ▼
    ┌──────────────────────┐
    │ Write to directory   │
    └─────────┬────────────┘
              │
              ▼
         SUCCESS!
```

## 4. FILE WRITE WORKFLOW

```
User: Write "Hello World" to "test.txt"
         │
         ▼
    ┌─────────────────────┐
    │ Find file in dir    │──── Not found ──→ ERROR
    └─────────┬───────────┘
              │ Found
              ▼
    ┌──────────────────────┐
    │ Read index block     │
    └─────────┬────────────┘
              │
              ▼
    ┌──────────────────────┐
    │ Calculate blocks     │
    │ needed for data      │
    └─────────┬────────────┘
              │
              ▼
    ┌──────────────────────┐
    │ Free old data blocks │
    │ (if overwriting)     │
    └─────────┬────────────┘
              │
              ▼
    ┌──────────────────────┐
    │ Allocate new blocks  │──── Fail ──→ ERROR: No space
    └─────────┬────────────┘
              │ Success
              ▼
    ┌──────────────────────┐
    │ Write data to blocks │
    │ Block 0: "Hello "    │
    │ Block 1: "World"     │
    └─────────┬────────────┘
              │
              ▼
    ┌──────────────────────┐
    │ Update index block   │
    │ pointers[0] = 100    │
    │ pointers[1] = 101    │
    └─────────┬────────────┘
              │
              ▼
    ┌──────────────────────┐
    │ Update dir entry     │
    │ - size: 11           │
    │ - modifiedTime: now  │
    └─────────┬────────────┘
              │
              ▼
         SUCCESS!
```

## 5. FILE READ WORKFLOW

```
User: Read "test.txt"
         │
         ▼
    ┌─────────────────────┐
    │ Find file in dir    │──── Not found ──→ ERROR
    └─────────┬───────────┘
              │ Found
              ▼
    ┌──────────────────────┐
    │ Get index block #    │
    │ from directory entry │
    └─────────┬────────────┘
              │
              ▼
    ┌──────────────────────┐
    │ Read index block     │
    └─────────┬────────────┘
              │
              ▼
    ┌──────────────────────┐
    │ Get data block list  │
    │ [100, 101, -1, ...]  │
    └─────────┬────────────┘
              │
              ▼
    ┌──────────────────────┐
    │ Read block 100       │──→ "Hello "
    └─────────┬────────────┘
              │
              ▼
    ┌──────────────────────┐
    │ Read block 101       │──→ "World"
    └─────────┬────────────┘
              │
              ▼
    ┌──────────────────────┐
    │ Concatenate data     │──→ "Hello World"
    └─────────┬────────────┘
              │
              ▼
      Return to user
```

## 6. BLOCK ALLOCATION PROCESS

```
Request: Allocate new block
         │
         ▼
    ┌─────────────────────────┐
    │ Scan block bitmap       │
    │ [F F T T T F F F ...]   │
    │  0 1 2 3 4 5 6 7        │
    └─────────┬───────────────┘
              │
              ▼
    ┌─────────────────────────┐
    │ Find first free block   │
    │ (marked as True)        │
    └─────────┬───────────────┘
              │
              ▼
       Found block #2
              │
              ▼
    ┌─────────────────────────┐
    │ Mark block as used      │
    │ bitmap[2] = False       │
    └─────────┬───────────────┘
              │
              ▼
    ┌─────────────────────────┐
    │ Decrement free count    │
    │ freeBlocks -= 1         │
    └─────────┬───────────────┘
              │
              ▼
      Return block #2
```

## 7. ENCRYPTION LAYER

```
WriteBlock(data):
         │
         ▼
    ┌──────────────────┐
    │ Copy data        │
    └────────┬─────────┘
             │
             ▼
    ┌──────────────────┐
    │ Encryption ON?   │──── No ──→ Write directly
    └────────┬─────────┘
             │ Yes
             ▼
    ┌──────────────────┐
    │ XOR each byte    │
    │ byte ^= key      │
    └────────┬─────────┘
             │
             ▼
    ┌──────────────────┐
    │ Write to disk    │
    └──────────────────┘

ReadBlock(buffer):
         │
         ▼
    ┌──────────────────┐
    │ Read from disk   │
    └────────┬─────────┘
             │
             ▼
    ┌──────────────────┐
    │ Encryption ON?   │──── No ──→ Return data
    └────────┬─────────┘
             │ Yes
             ▼
    ┌──────────────────┐
    │ XOR each byte    │
    │ byte ^= key      │
    └────────┬─────────┘
             │
             ▼
      Return decrypted data
```

## 8. DATA STRUCTURES MEMORY LAYOUT

```
DirectoryEntry (128 bytes):
┌────────────────────────────────────┐
│ name[64]           (64 bytes)      │
│ nameLength         (1 byte)        │
│ isDirectory        (1 byte)        │
│ indexBlock         (4 bytes)       │
│ fileSize           (4 bytes)       │
│ createdTime        (8 bytes)       │
│ modifiedTime       (8 bytes)       │
│ attributes         (1 byte)        │
│ reserved[20]       (20 bytes)      │
└────────────────────────────────────┘

IndexBlock (1024 bytes):
┌────────────────────────────────────┐
│ blockPointers[0]   (4 bytes)       │
│ blockPointers[1]   (4 bytes)       │
│ blockPointers[2]   (4 bytes)       │
│ ...                                 │
│ blockPointers[255] (4 bytes)       │
└────────────────────────────────────┘

Superblock (1024 bytes):
┌────────────────────────────────────┐
│ signature[8]       (8 bytes)       │
│ blockSize          (4 bytes)       │
│ totalBlocks        (4 bytes)       │
│ freeBlocks         (4 bytes)       │
│ rootDirBlock       (4 bytes)       │
│ maxFileBlocks      (4 bytes)       │
│ maxDirEntries      (4 bytes)       │
│ maxFileNameSize    (4 bytes)       │
│ encryptionEnabled  (1 byte)        │
│ reserved[987]      (987 bytes)     │
└────────────────────────────────────┘
```

## 9. EXAMPLE: Storing "Hello World"

```
Step 1: File Creation
┌────────────────────────────────────┐
│ Directory Entry Created:           │
│ - name: "hello.txt"                │
│ - indexBlock: 10                   │
│ - size: 0                          │
└────────────────────────────────────┘

Step 2: Write Data
┌────────────────────────────────────┐
│ Allocate blocks: [100, 101]       │
└────────────────────────────────────┘

Step 3: Update Index Block (Block 10)
┌────────────────────────────────────┐
│ blockPointers[0] = 100             │
│ blockPointers[1] = 101             │
│ blockPointers[2...255] = -1        │
└────────────────────────────────────┘

Step 4: Write Data to Blocks
Block 100:                Block 101:
┌──────────┐             ┌──────────┐
│ "Hello " │             │ "World"  │
└──────────┘             └──────────┘

Step 5: Update Directory
┌────────────────────────────────────┐
│ Directory Entry Updated:           │
│ - size: 11                         │
│ - modifiedTime: 2026-01-04         │
└────────────────────────────────────┘

Final Layout:
┌─────────────────────────────────────┐
│ Block 0:  Superblock                │
│ Block 1:  Root Directory            │
│           └─ Entry: hello.txt       │
│               (points to block 10)  │
│ Block 10: Index Block               │
│           └─ Points to: [100, 101]  │
│ Block 100: "Hello "                 │
│ Block 101: "World"                  │
└─────────────────────────────────────┘
```

## 10. COMPARISON: Indexed vs Linked Allocation

```
INDEXED ALLOCATION (This Implementation):
┌────────────────────────────────────┐
│ Index Block                        │
│ ┌────────────────────────────────┐ │
│ │ [10] → Block 10 (data)        │ │
│ │ [15] → Block 15 (data)        │ │
│ │ [7]  → Block 7  (data)        │ │
│ └────────────────────────────────┘ │
└────────────────────────────────────┘
  │      │      │
  ▼      ▼      ▼
Data   Data   Data
Block  Block  Block

Advantages:
✓ Direct access (O(1))
✓ Easy random access
✓ No fragmentation issues
✓ Simple to grow/shrink

LINKED ALLOCATION (FAT):
┌──────┐  ┌──────┐  ┌──────┐
│ B10  │→ │ B15  │→ │ B7   │→ EOF
│ Data │  │ Data │  │ Data │
└──────┘  └──────┘  └──────┘

Disadvantages:
✗ Sequential access (O(n))
✗ Slow random access
✗ Pointer overhead
✗ Fragmentation
```

---

These diagrams provide a complete visual understanding of the
indexed file system architecture and operation.

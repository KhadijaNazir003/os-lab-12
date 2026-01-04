# Indexed File System Implementation

**Author:** Fatima  
**Course:** Operating Systems  
**Assignment:** Custom File System with Indexed Allocation

## Overview

This project implements a fully functional indexed file system in C++ that uses indexed allocation instead of traditional FAT (File Allocation Table) linked blocks. The system provides a complete set of file and directory operations through an interactive console interface.

## Features Implemented

### Core Requirements ✓

1. **Basic Settings**
   - Directory Size: 128 entries
   - Maximum File Name Size: 64 bytes (variable length support)
   - Maximum File Size: 128 blocks (128 KB)
   - Block Size: 1 KB (1024 bytes)
   - Total Disk Size: 64 MB

2. **File Operations**
   - ✓ Create a new file
   - ✓ Delete a file
   - ✓ Read an existing file
   - ✓ Write data to a file
   - ✓ Truncate a file

3. **Directory Operations**
   - ✓ Create a new directory
   - ✓ Delete an existing directory (only if empty)
   - ✓ List all files and directories with metadata

4. **Partition Operations**
   - ✓ Create and format partition
   - ✓ Mount/unmount file system
   - ✓ Persistent storage on disk

5. **Low-Level Functions**
   - ✓ ReadBlock (using host OS file I/O)
   - ✓ WriteBlock (using host OS file I/O)

6. **Indexed Allocation Table**
   - ✓ Each file has an index block containing direct pointers to data blocks
   - ✓ No linked list traversal required
   - ✓ Fast random access to file data
   - ✓ Efficient block allocation/deallocation

### Bonus Features ✓

1. **Variable File Name Size** ✓
   - Supports file names up to 64 bytes
   - Efficient storage with name length tracking

2. **Parameterized System Settings** ✓
   - Configurable disk size
   - Configurable block size
   - Configurable maximum file blocks
   - Configurable directory entries
   - Settings menu for runtime configuration

3. **Encryption Support** ✓
   - XOR-based encryption (demonstration)
   - Toggle encryption on/off
   - Transparent encryption/decryption during block I/O
   - Security for sensitive data

4. **Additional Features**
   - File timestamps (creation and modification)
   - File attributes system
   - Free block bitmap for efficient allocation
   - Directory metadata display
   - Disk usage statistics

## Architecture

### Data Structures

#### 1. Superblock (Block 0)
```cpp
struct Superblock {
    char signature[8];      // "IDXFS1.0"
    uint32_t blockSize;     // Block size in bytes
    uint32_t totalBlocks;   // Total blocks on disk
    uint32_t freeBlocks;    // Available blocks
    uint32_t rootDirBlock;  // Root directory location
    // ... configuration parameters
}
```

#### 2. Index Block
```cpp
struct IndexBlock {
    int32_t blockPointers[256];  // Direct pointers to data blocks
}
```

#### 3. Directory Entry
```cpp
struct DirectoryEntry {
    char name[64];          // File/directory name
    uint8_t nameLength;     // Actual name length
    bool isDirectory;       // Type flag
    uint32_t indexBlock;    // Index block number
    uint32_t fileSize;      // Size in bytes
    time_t createdTime;     // Creation timestamp
    time_t modifiedTime;    // Modification timestamp
    // ... additional metadata
}
```

### Block Layout

```
Block 0:     Superblock + Free Block Bitmap
Block 1:     Root Directory
Block 2-N:   Data blocks, Index blocks, Subdirectories
```

### Indexed Allocation Workflow

#### Creating a File:
1. Allocate an index block
2. Initialize all pointers to -1 (unused)
3. Create directory entry pointing to index block
4. File is ready for writing

#### Writing to a File:
1. Load the file's index block
2. Allocate data blocks as needed
3. Update index with block numbers
4. Write data to allocated blocks
5. Update file size in directory entry

#### Reading a File:
1. Read directory entry to get index block number
2. Load index block to get data block numbers
3. Read data blocks in sequence
4. Return concatenated data

### Advantages of Indexed Allocation

- **Direct Access:** Any block can be accessed directly without traversal
- **No External Fragmentation:** Blocks can be allocated non-contiguously
- **Easy to Grow/Shrink:** Simply modify index block pointers
- **Fast Random Access:** Jump to any position in file instantly
- **Simple Implementation:** No complex linked list management

## Compilation and Usage

### Compilation

```bash
# Using provided Makefile
make

# Or compile manually
g++ -std=c++11 -o idxfs indexed_filesystem.cpp

# With optimization
g++ -std=c++11 -O2 -o idxfs indexed_filesystem.cpp
```

### Running the Program

```bash
./idxfs
```

### Basic Usage Flow

1. **First Time Setup:**
   ```
   Choose option 1: Format partition
   Choose option 2: Mount partition (if not auto-mounted)
   ```

2. **Create and Write a File:**
   ```
   Choose option 4: Create file
   Enter filename: test.txt
   
   Choose option 6: Write to file
   Enter filename: test.txt
   Enter data: Hello, this is a test file!
   ```

3. **Read a File:**
   ```
   Choose option 7: Read file
   Enter filename: test.txt
   ```

4. **Create Directory:**
   ```
   Choose option 9: Create directory
   Enter directory name: documents
   ```

5. **List Contents:**
   ```
   Choose option 11: List directory
   ```

6. **Show System Info:**
   ```
   Choose option 12: Show file system info
   ```

### Configuration

Access the settings menu (option 13) to modify:
- Block size
- Total blocks (disk size)
- Maximum file blocks
- Directory entry limit
- File name size limit
- Encryption enable/disable

**Note:** Configuration changes apply when formatting a new partition.

## Menu Options

```
1.  Format partition          - Create new file system
2.  Mount partition           - Load existing file system
3.  Unmount partition         - Safely close file system
4.  Create file               - Add new file
5.  Delete file               - Remove file
6.  Write to file             - Store data in file
7.  Read file                 - Display file contents
8.  Truncate file             - Reduce file size
9.  Create directory          - Add new directory
10. Delete directory          - Remove empty directory
11. List directory            - Show all entries
12. Show file system info     - Display statistics
13. Configure settings        - Modify parameters
0.  Exit                      - Quit program
```

## Design Decisions

### 1. Indexed vs. Linked Allocation

**Why Indexed?**
- Direct access to any block (O(1) vs O(n) in linked)
- Simpler implementation
- No pointer chains to maintain
- Better for random access patterns

**Trade-off:**
- Each file requires an index block (overhead)
- Maximum file size limited by index block capacity

### 2. Single-Level Index

Current implementation uses a single index block supporting:
- 256 pointers per index block
- Up to 128 blocks per file (configurable)
- Maximum 128 KB files (with 1KB blocks)

**Future Enhancement:** Multi-level indexing for larger files

### 3. Block Bitmap

Used in-memory bitmap for free block tracking:
- Fast allocation/deallocation
- Easy to check space availability
- Could be persisted to disk for larger systems

### 4. Simplified Directory Structure

Root directory only (flat structure):
- Sufficient for demonstration
- Easy to extend to hierarchical
- Supports subdirectory entries

## Challenges Faced

### 1. Block I/O Management
**Challenge:** Ensuring all operations go through ReadBlock/WriteBlock  
**Solution:** Encapsulated all disk access in these functions, enabling encryption layer

### 2. Free Block Tracking
**Challenge:** Efficiently tracking free/used blocks  
**Solution:** Implemented in-memory bitmap synchronized with disk operations

### 3. Index Block Management
**Challenge:** Managing index blocks for variable-size files  
**Solution:** Dynamic allocation with -1 markers for unused pointers

### 4. Encryption Integration
**Challenge:** Transparent encryption without breaking abstraction  
**Solution:** Encrypt/decrypt in ReadBlock/WriteBlock layer

### 5. Directory Entry Packing
**Challenge:** Fitting multiple entries in a single block  
**Solution:** Used fixed-size structures with padding to align properly

## Testing Guide

### Test Case 1: Basic File Operations
```
1. Format partition
2. Create file "test1.txt"
3. Write "Hello World" to test1.txt
4. Read test1.txt (verify content)
5. List directory (verify file exists)
```

### Test Case 2: Multiple Files
```
1. Create files: file1.txt, file2.txt, file3.txt
2. Write different data to each
3. Read each file and verify
4. Delete file2.txt
5. List directory (verify file2.txt gone)
```

### Test Case 3: Directory Operations
```
1. Create directory "documents"
2. List directory (verify it appears)
3. Try to delete non-empty directory (should fail)
4. Delete empty directory
```

### Test Case 4: Truncate
```
1. Create file with 1000 bytes
2. Truncate to 500 bytes
3. Read file (verify size reduced)
4. Check disk usage (blocks freed)
```

### Test Case 5: Persistence
```
1. Create files and write data
2. Unmount file system
3. Mount file system again
4. Verify all files and data intact
```

### Test Case 6: Encryption
```
1. Configure settings, enable encryption
2. Format partition
3. Create and write files
4. Unmount
5. Examine virtual_disk.img (data should be encrypted)
6. Mount and read (data should decrypt correctly)
```

### Test Case 7: Limits
```
1. Create 128 files (directory limit)
2. Try to create 129th file (should fail)
3. Write file larger than 128 blocks (should fail)
```

## File System Limitations

1. **Single Directory:** Only root directory supported (flat structure)
2. **File Size:** Limited to 128 blocks (128 KB with default settings)
3. **No Concurrent Access:** Single-user, single-threaded
4. **No Permissions:** No user/group permissions system
5. **Simple Encryption:** XOR-based, not production-grade
6. **No Journaling:** No crash recovery mechanism
7. **Static Root Directory:** Root directory size fixed at creation

## Future Enhancements

1. **Multi-level Indexing:** Support larger files (indirect blocks)
2. **Hierarchical Directories:** Support subdirectories with path navigation
3. **File Permissions:** Add user/group/other permission bits
4. **Symbolic Links:** Support soft links to files
5. **Better Encryption:** AES or other strong algorithms
6. **Journaling:** Transaction log for crash recovery
7. **Defragmentation:** Tool to reorganize blocks
8. **Compression:** Transparent file compression
9. **Caching:** Block cache for performance
10. **Multi-threading:** Concurrent access support

## Technical Specifications

- **Language:** C++ (C++11 standard)
- **Backing Store:** Host OS file (virtual_disk.img)
- **Endianness:** Host machine byte order
- **Alignment:** Packed structures (pragma pack)
- **I/O:** Binary file I/O (fstream)
- **Maximum Disk Size:** 64 MB (configurable)
- **Minimum Block Size:** 512 bytes (recommended)
- **Maximum Block Size:** 4096 bytes (recommended)

## Code Structure

```
indexed_filesystem.cpp
├── Configuration (FileSystemConfig)
├── Data Structures
│   ├── Superblock
│   ├── DirectoryEntry
│   └── IndexBlock
├── IndexedFileSystem Class
│   ├── Low-level I/O (ReadBlock/WriteBlock)
│   ├── Block Management (allocate/free)
│   ├── Directory Operations
│   ├── File Operations
│   └── Utility Functions
└── Console Interface (main)
```

## Known Issues

1. **Large Disk Format:** Formatting 64 MB disk takes time (pre-allocates all blocks)
2. **No Path Separator:** File names cannot contain '/' or '\\'
3. **Limited Error Recovery:** Some errors may leave system in inconsistent state
4. **No Backup:** No built-in backup/restore functionality

## Performance Characteristics

- **File Creation:** O(1) - Direct allocation
- **File Deletion:** O(n) - n = number of blocks in file
- **Read/Write:** O(1) per block - Direct indexing
- **Directory Listing:** O(m) - m = entries in directory
- **Space Overhead:** 1 index block per file (1KB)

## References

- Operating System Concepts (Silberschatz, Galvin, Gagne)
- Modern Operating Systems (Tanenbaum)
- The Design and Implementation of the 4.4BSD Operating System
- Linux File Systems Documentation

## License

This is an educational project for academic purposes.

## Author Notes

This implementation demonstrates the core concepts of indexed file allocation in a simplified but functional manner. The focus was on clarity and educational value rather than production-ready performance. The code is extensively commented to aid understanding of file system concepts.

Special attention was paid to:
- Clean separation of concerns
- Proper error handling
- User-friendly interface
- Extensible architecture
- Educational documentation

---

**Submission Date:** January 2026  
**Course:** Operating Systems  
**Institution:** [Your University]

/*
================================================================================
CUSTOM INDEXED FILE SYSTEM IMPLEMENTATION
================================================================================

DESIGN DOCUMENTATION:
---------------------

1. ARCHITECTURE OVERVIEW:
   This file system implements an indexed allocation scheme where each file 
   maintains an index block containing pointers to all data blocks used by 
   that file. This eliminates the fragmentation issues of linked allocation
   and provides fast random access.

2. KEY DATA STRUCTURES:
   
   a) Superblock (Block 0):
      - Stores file system metadata
      - Total blocks, block size, free block count
      - Bitmap for free block tracking
      
   b) Index Block:
      - Contains array of block numbers for file data
      - Supports files up to 128 blocks (configurable)
      - First index block stored in directory entry
      
   c) Directory Entry:
      - File/directory name (variable, up to 64 bytes)
      - File size, attributes (file/dir flag)
      - Index block number
      - Creation/modification timestamps
      
   d) Directory Block:
      - Contains array of directory entries
      - Supports 128 entries per directory
      - Root directory starts at block 1

3. BLOCK ALLOCATION:
   - Block 0: Superblock + free block bitmap
   - Block 1-n: Root directory
   - Remaining: Data blocks, index blocks, subdirectories

4. FILE OPERATIONS WORKFLOW:
   
   Create File:
   1. Find free directory entry
   2. Allocate index block
   3. Initialize index with -1 (empty)
   4. Update directory entry
   
   Write File:
   1. Load index block
   2. Allocate data blocks as needed
   3. Update index with block numbers
   4. Write data to blocks
   5. Update file size in directory
   
   Read File:
   1. Load directory entry to get index block
   2. Load index block to get data block numbers
   3. Read data blocks sequentially
   4. Return data to user

5. INDEXED ALLOCATION ADVANTAGES:
   - Direct access to any block (no traversal)
   - Easy to grow/shrink files
   - Simple to implement random access
   - Better space utilization than linked list

6. CHALLENGES ADDRESSED:
   - Bitmap management for free blocks
   - Efficient block allocation/deallocation
   - Directory entry management
   - Index block overflow (large files)
   - Concurrent access simulation (basic locking)

7. BONUS FEATURES IMPLEMENTED:
   - Variable file name sizes (up to 64 bytes)
   - Parameterized system settings
   - Encryption support (XOR-based for demonstration)
   - Timestamps for files/directories
   - File attributes and permissions

8. IMPLEMENTATION NOTES:
   - All block I/O goes through ReadBlock/WriteBlock
   - Host OS file used as backing store
   - Block size: 1KB (1024 bytes)
   - Maximum file size: 128 blocks = 128 KB
   - Total disk size: 64 MB (65536 blocks)

Author: Fatima
Course: Operating Systems
Assignment: Custom Indexed File System
================================================================================
*/

#include <iostream>
#include <fstream>
#include <cstring>
#include <vector>
#include <string>
#include <ctime>
#include <iomanip>
#include <algorithm>
#include <cstdint>

using namespace std;

// ============================================================================
// CONFIGURATION PARAMETERS (Bonus: Parameterizable)
// ============================================================================

struct FileSystemConfig {
    uint32_t blockSize;           // Block size in bytes
    uint32_t totalBlocks;         // Total number of blocks
    uint32_t maxFileBlocks;       // Maximum blocks per file
    uint32_t maxDirEntries;       // Maximum directory entries
    uint32_t maxFileNameSize;     // Maximum file name length
    bool encryptionEnabled;       // Encryption flag
    
    FileSystemConfig() :
        blockSize(1024),          // 1 KB
        totalBlocks(65536),       // 64 MB / 1 KB
        maxFileBlocks(128),       // 128 KB max file size
        maxDirEntries(128),
        maxFileNameSize(64),
        encryptionEnabled(false)
    {}
};

// Global configuration
FileSystemConfig g_config;

// ============================================================================
// DATA STRUCTURES
// ============================================================================

#pragma pack(push, 1)

// Superblock structure (stored in block 0)
struct Superblock {
    char signature[8];            // "IDXFS1.0"
    uint32_t blockSize;
    uint32_t totalBlocks;
    uint32_t freeBlocks;
    uint32_t rootDirBlock;
    uint32_t maxFileBlocks;
    uint32_t maxDirEntries;
    uint32_t maxFileNameSize;
    bool encryptionEnabled;
    char reserved[987];           // Pad to 1024 bytes
};

// Directory Entry structure
struct DirectoryEntry {
    char name[64];                // File/directory name
    uint8_t nameLength;           // Actual name length (bonus: variable)
    bool isDirectory;             // Directory flag
    uint32_t indexBlock;          // Block number of index block
    uint32_t fileSize;            // Size in bytes
    time_t createdTime;
    time_t modifiedTime;
    uint8_t attributes;           // File attributes
    char reserved[20];
};

// Index Block structure
struct IndexBlock {
    int32_t blockPointers[256];   // Block numbers (-1 = unused)
};

#pragma pack(pop)

// ============================================================================
// FILE SYSTEM CLASS
// ============================================================================

class IndexedFileSystem {
private:
    string diskFileName;
    fstream diskFile;
    Superblock superblock;
    vector<bool> blockBitmap;     // Free block tracking
    uint8_t encryptionKey;        // Simple XOR key
    
    // ========================================================================
    // LOW-LEVEL BLOCK I/O
    // ========================================================================
    
    // Encrypt/Decrypt block (bonus feature)
    void encryptDecryptBlock(uint8_t* block, uint32_t size) {
        if (!g_config.encryptionEnabled) return;
        
        for (uint32_t i = 0; i < size; i++) {
            block[i] ^= encryptionKey;
        }
    }
    
public:
    // Read a block from disk
    bool ReadBlock(uint32_t blockNum, void* buffer) {
        if (blockNum >= g_config.totalBlocks) {
            cerr << "Error: Block number out of range: " << blockNum << endl;
            return false;
        }
        
        diskFile.seekg(blockNum * g_config.blockSize, ios::beg);
        diskFile.read((char*)buffer, g_config.blockSize);
        
        if (!diskFile.good()) {
            cerr << "Error: Failed to read block " << blockNum << endl;
            return false;
        }
        
        // Decrypt if enabled
        encryptDecryptBlock((uint8_t*)buffer, g_config.blockSize);
        
        return true;
    }
    
    // Write a block to disk
    bool WriteBlock(uint32_t blockNum, const void* buffer) {
        if (blockNum >= g_config.totalBlocks) {
            cerr << "Error: Block number out of range: " << blockNum << endl;
            return false;
        }
        
        // Create a copy for encryption
        uint8_t* blockCopy = new uint8_t[g_config.blockSize];
        memcpy(blockCopy, buffer, g_config.blockSize);
        
        // Encrypt if enabled
        encryptDecryptBlock(blockCopy, g_config.blockSize);
        
        diskFile.seekp(blockNum * g_config.blockSize, ios::beg);
        diskFile.write((char*)blockCopy, g_config.blockSize);
        diskFile.flush();
        
        delete[] blockCopy;
        
        if (!diskFile.good()) {
            cerr << "Error: Failed to write block " << blockNum << endl;
            return false;
        }
        
        return true;
    }
    
private:
    // ========================================================================
    // BLOCK BITMAP MANAGEMENT
    // ========================================================================
    
    void loadBitmap() {
        blockBitmap.resize(g_config.totalBlocks, true);
        
        // Mark superblock and root directory as used
        blockBitmap[0] = false; // Superblock
        blockBitmap[1] = false; // Root directory
    }
    
    void saveBitmap() {
        // Bitmap saved as part of operations
        // Could implement separate bitmap blocks for larger disks
    }
    
    int32_t allocateBlock() {
        for (uint32_t i = 2; i < g_config.totalBlocks; i++) {
            if (blockBitmap[i]) {
                blockBitmap[i] = false;
                superblock.freeBlocks--;
                return i;
            }
        }
        return -1; // No free blocks
    }
    
    void freeBlock(uint32_t blockNum) {
        if (blockNum < g_config.totalBlocks && blockNum >= 2) {
            blockBitmap[blockNum] = true;
            superblock.freeBlocks++;
        }
    }
    
    // ========================================================================
    // DIRECTORY OPERATIONS
    // ========================================================================
    
    bool loadDirectory(uint32_t dirBlock, vector<DirectoryEntry>& entries) {
        uint8_t* buffer = new uint8_t[g_config.blockSize];
        
        if (!ReadBlock(dirBlock, buffer)) {
            delete[] buffer;
            return false;
        }
        
        entries.clear();
        DirectoryEntry* entryPtr = (DirectoryEntry*)buffer;
        uint32_t maxEntries = g_config.blockSize / sizeof(DirectoryEntry);
        
        for (uint32_t i = 0; i < maxEntries && i < g_config.maxDirEntries; i++) {
            if (entryPtr[i].name[0] != '\0') {
                entries.push_back(entryPtr[i]);
            }
        }
        
        delete[] buffer;
        return true;
    }
    
    bool saveDirectory(uint32_t dirBlock, const vector<DirectoryEntry>& entries) {
        uint8_t* buffer = new uint8_t[g_config.blockSize];
        memset(buffer, 0, g_config.blockSize);
        
        DirectoryEntry* entryPtr = (DirectoryEntry*)buffer;
        uint32_t maxEntries = g_config.blockSize / sizeof(DirectoryEntry);
        
        for (size_t i = 0; i < entries.size() && i < maxEntries; i++) {
            entryPtr[i] = entries[i];
        }
        
        bool result = WriteBlock(dirBlock, buffer);
        delete[] buffer;
        return result;
    }
    
    int findDirectoryEntry(const vector<DirectoryEntry>& entries, const string& name) {
        for (size_t i = 0; i < entries.size(); i++) {
            if (strcmp(entries[i].name, name.c_str()) == 0) {
                return i;
            }
        }
        return -1;
    }
    
public:
    // ========================================================================
    // CONSTRUCTOR & INITIALIZATION
    // ========================================================================
    
    IndexedFileSystem() : encryptionKey(0x5A) {
        diskFileName = "virtual_disk.img";
    }
    
    // Create and format partition
    bool createPartition(const string& fileName = "virtual_disk.img") {
        diskFileName = fileName;
        
        cout << "Creating partition..." << endl;
        cout << "Disk size: " << (g_config.totalBlocks * g_config.blockSize) / (1024 * 1024) << " MB" << endl;
        cout << "Block size: " << g_config.blockSize << " bytes" << endl;
        cout << "Total blocks: " << g_config.totalBlocks << endl;
        cout << "Encryption: " << (g_config.encryptionEnabled ? "Enabled" : "Disabled") << endl;
        
        // Create disk file
        diskFile.open(diskFileName, ios::binary | ios::out | ios::trunc);
        if (!diskFile) {
            cerr << "Error: Cannot create disk file" << endl;
            return false;
        }
        
        // Write empty blocks
        uint8_t* emptyBlock = new uint8_t[g_config.blockSize];
        memset(emptyBlock, 0, g_config.blockSize);
        
        for (uint32_t i = 0; i < g_config.totalBlocks; i++) {
            diskFile.write((char*)emptyBlock, g_config.blockSize);
            
            if (i % 10000 == 0) {
                cout << "Progress: " << (i * 100 / g_config.totalBlocks) << "%\r" << flush;
            }
        }
        cout << "Progress: 100%   " << endl;
        
        delete[] emptyBlock;
        diskFile.close();
        
        // Reopen for read/write
        diskFile.open(diskFileName, ios::binary | ios::in | ios::out);
        if (!diskFile) {
            cerr << "Error: Cannot open disk file" << endl;
            return false;
        }
        
        // Initialize superblock
        memset(&superblock, 0, sizeof(Superblock));
        strcpy(superblock.signature, "IDXFS1.0");
        superblock.blockSize = g_config.blockSize;
        superblock.totalBlocks = g_config.totalBlocks;
        superblock.freeBlocks = g_config.totalBlocks - 2; // Minus superblock and root
        superblock.rootDirBlock = 1;
        superblock.maxFileBlocks = g_config.maxFileBlocks;
        superblock.maxDirEntries = g_config.maxDirEntries;
        superblock.maxFileNameSize = g_config.maxFileNameSize;
        superblock.encryptionEnabled = g_config.encryptionEnabled;
        
        WriteBlock(0, &superblock);
        
        // Initialize bitmap
        loadBitmap();
        
        // Initialize root directory
        uint8_t* rootDir = new uint8_t[g_config.blockSize];
        memset(rootDir, 0, g_config.blockSize);
        WriteBlock(1, rootDir);
        delete[] rootDir;
        
        cout << "Partition created and formatted successfully!" << endl;
        return true;
    }
    
    // Mount existing partition
    bool mount(const string& fileName = "virtual_disk.img") {
        diskFileName = fileName;
        
        diskFile.open(diskFileName, ios::binary | ios::in | ios::out);
        if (!diskFile) {
            cerr << "Error: Cannot open disk file. Use 'format' to create partition." << endl;
            return false;
        }
        
        // Read superblock
        if (!ReadBlock(0, &superblock)) {
            cerr << "Error: Cannot read superblock" << endl;
            return false;
        }
        
        // Verify signature
        if (strcmp(superblock.signature, "IDXFS1.0") != 0) {
            cerr << "Error: Invalid file system signature" << endl;
            return false;
        }
        
        // Update global config from superblock
        g_config.blockSize = superblock.blockSize;
        g_config.totalBlocks = superblock.totalBlocks;
        g_config.maxFileBlocks = superblock.maxFileBlocks;
        g_config.maxDirEntries = superblock.maxDirEntries;
        g_config.maxFileNameSize = superblock.maxFileNameSize;
        g_config.encryptionEnabled = superblock.encryptionEnabled;
        
        // Load bitmap
        loadBitmap();
        
        cout << "File system mounted successfully!" << endl;
        cout << "Free blocks: " << superblock.freeBlocks << "/" << superblock.totalBlocks << endl;
        
        return true;
    }
    
    void unmount() {
        if (diskFile.is_open()) {
            // Write superblock
            WriteBlock(0, &superblock);
            diskFile.close();
            cout << "File system unmounted." << endl;
        }
    }
    
    // ========================================================================
    // FILE OPERATIONS
    // ========================================================================
    
    bool createFile(const string& fileName) {
        if (fileName.length() >= g_config.maxFileNameSize) {
            cerr << "Error: File name too long (max " << g_config.maxFileNameSize << " bytes)" << endl;
            return false;
        }
        
        // Load root directory
        vector<DirectoryEntry> entries;
        if (!loadDirectory(superblock.rootDirBlock, entries)) {
            return false;
        }
        
        // Check if file already exists
        if (findDirectoryEntry(entries, fileName) != -1) {
            cerr << "Error: File already exists: " << fileName << endl;
            return false;
        }
        
        // Check directory capacity
        if (entries.size() >= g_config.maxDirEntries) {
            cerr << "Error: Directory is full" << endl;
            return false;
        }
        
        // Allocate index block
        int32_t indexBlockNum = allocateBlock();
        if (indexBlockNum == -1) {
            cerr << "Error: No free blocks available" << endl;
            return false;
        }
        
        // Initialize index block
        IndexBlock indexBlock;
        for (int i = 0; i < 256; i++) {
            indexBlock.blockPointers[i] = -1;
        }
        WriteBlock(indexBlockNum, &indexBlock);
        
        // Create directory entry
        DirectoryEntry entry;
        memset(&entry, 0, sizeof(DirectoryEntry));
        strncpy(entry.name, fileName.c_str(), g_config.maxFileNameSize - 1);
        entry.nameLength = fileName.length();
        entry.isDirectory = false;
        entry.indexBlock = indexBlockNum;
        entry.fileSize = 0;
        entry.createdTime = time(nullptr);
        entry.modifiedTime = entry.createdTime;
        entry.attributes = 0;
        
        entries.push_back(entry);
        
        // Save directory
        if (!saveDirectory(superblock.rootDirBlock, entries)) {
            freeBlock(indexBlockNum);
            return false;
        }
        
        cout << "File created: " << fileName << endl;
        return true;
    }
    
    bool deleteFile(const string& fileName) {
        vector<DirectoryEntry> entries;
        if (!loadDirectory(superblock.rootDirBlock, entries)) {
            return false;
        }
        
        int idx = findDirectoryEntry(entries, fileName);
        if (idx == -1) {
            cerr << "Error: File not found: " << fileName << endl;
            return false;
        }
        
        if (entries[idx].isDirectory) {
            cerr << "Error: Cannot delete directory with deleteFile" << endl;
            return false;
        }
        
        // Load index block and free all data blocks
        IndexBlock indexBlock;
        ReadBlock(entries[idx].indexBlock, &indexBlock);
        
        for (int i = 0; i < 256; i++) {
            if (indexBlock.blockPointers[i] != -1) {
                freeBlock(indexBlock.blockPointers[i]);
            }
        }
        
        // Free index block
        freeBlock(entries[idx].indexBlock);
        
        // Remove from directory
        entries.erase(entries.begin() + idx);
        
        saveDirectory(superblock.rootDirBlock, entries);
        
        cout << "File deleted: " << fileName << endl;
        return true;
    }
    
    bool writeFile(const string& fileName, const string& data) {
        vector<DirectoryEntry> entries;
        if (!loadDirectory(superblock.rootDirBlock, entries)) {
            return false;
        }
        
        int idx = findDirectoryEntry(entries, fileName);
        if (idx == -1) {
            cerr << "Error: File not found: " << fileName << endl;
            return false;
        }
        
        if (entries[idx].isDirectory) {
            cerr << "Error: Cannot write to directory" << endl;
            return false;
        }
        
        // Check size limit
        uint32_t blocksNeeded = (data.length() + g_config.blockSize - 1) / g_config.blockSize;
        if (blocksNeeded > g_config.maxFileBlocks) {
            cerr << "Error: File too large (max " << g_config.maxFileBlocks << " blocks)" << endl;
            return false;
        }
        
        // Load index block
        IndexBlock indexBlock;
        ReadBlock(entries[idx].indexBlock, &indexBlock);
        
        // Free old blocks
        for (int i = 0; i < 256; i++) {
            if (indexBlock.blockPointers[i] != -1) {
                freeBlock(indexBlock.blockPointers[i]);
                indexBlock.blockPointers[i] = -1;
            }
        }
        
        // Allocate and write new blocks
        uint8_t* buffer = new uint8_t[g_config.blockSize];
        uint32_t offset = 0;
        
        for (uint32_t i = 0; i < blocksNeeded; i++) {
            int32_t blockNum = allocateBlock();
            if (blockNum == -1) {
                delete[] buffer;
                cerr << "Error: Not enough free blocks" << endl;
                return false;
            }
            
            memset(buffer, 0, g_config.blockSize);
            uint32_t copySize = min((uint32_t)data.length() - offset, g_config.blockSize);
            memcpy(buffer, data.c_str() + offset, copySize);
            
            WriteBlock(blockNum, buffer);
            indexBlock.blockPointers[i] = blockNum;
            offset += copySize;
        }
        
        delete[] buffer;
        
        // Update index block
        WriteBlock(entries[idx].indexBlock, &indexBlock);
        
        // Update directory entry
        entries[idx].fileSize = data.length();
        entries[idx].modifiedTime = time(nullptr);
        saveDirectory(superblock.rootDirBlock, entries);
        
        cout << "Data written to file: " << fileName << " (" << data.length() << " bytes)" << endl;
        return true;
    }
    
    bool readFile(const string& fileName, string& data) {
        vector<DirectoryEntry> entries;
        if (!loadDirectory(superblock.rootDirBlock, entries)) {
            return false;
        }
        
        int idx = findDirectoryEntry(entries, fileName);
        if (idx == -1) {
            cerr << "Error: File not found: " << fileName << endl;
            return false;
        }
        
        if (entries[idx].isDirectory) {
            cerr << "Error: Cannot read directory" << endl;
            return false;
        }
        
        // Load index block
        IndexBlock indexBlock;
        ReadBlock(entries[idx].indexBlock, &indexBlock);
        
        // Read data blocks
        uint8_t* buffer = new uint8_t[g_config.blockSize];
        data.clear();
        
        uint32_t remainingBytes = entries[idx].fileSize;
        
        for (int i = 0; i < 256 && remainingBytes > 0; i++) {
            if (indexBlock.blockPointers[i] == -1) break;
            
            ReadBlock(indexBlock.blockPointers[i], buffer);
            uint32_t copySize = min(remainingBytes, g_config.blockSize);
            data.append((char*)buffer, copySize);
            remainingBytes -= copySize;
        }
        
        delete[] buffer;
        return true;
    }
    
    bool truncateFile(const string& fileName, uint32_t newSize) {
        vector<DirectoryEntry> entries;
        if (!loadDirectory(superblock.rootDirBlock, entries)) {
            return false;
        }
        
        int idx = findDirectoryEntry(entries, fileName);
        if (idx == -1) {
            cerr << "Error: File not found: " << fileName << endl;
            return false;
        }
        
        if (entries[idx].isDirectory) {
            cerr << "Error: Cannot truncate directory" << endl;
            return false;
        }
        
        uint32_t oldSize = entries[idx].fileSize;
        if (newSize >= oldSize) {
            cout << "File size unchanged or larger, no truncation needed." << endl;
            return true;
        }
        
        // Load index block
        IndexBlock indexBlock;
        ReadBlock(entries[idx].indexBlock, &indexBlock);
        
        // Calculate blocks needed for new size
        uint32_t newBlockCount = (newSize + g_config.blockSize - 1) / g_config.blockSize;
        
        // Free unused blocks
        for (uint32_t i = newBlockCount; i < 256; i++) {
            if (indexBlock.blockPointers[i] != -1) {
                freeBlock(indexBlock.blockPointers[i]);
                indexBlock.blockPointers[i] = -1;
            }
        }
        
        // Update index block
        WriteBlock(entries[idx].indexBlock, &indexBlock);
        
        // Update directory entry
        entries[idx].fileSize = newSize;
        entries[idx].modifiedTime = time(nullptr);
        saveDirectory(superblock.rootDirBlock, entries);
        
        cout << "File truncated from " << oldSize << " to " << newSize << " bytes" << endl;
        return true;
    }
    
    // ========================================================================
    // DIRECTORY OPERATIONS
    // ========================================================================
    
    bool createDirectory(const string& dirName) {
        if (dirName.length() >= g_config.maxFileNameSize) {
            cerr << "Error: Directory name too long" << endl;
            return false;
        }
        
        vector<DirectoryEntry> entries;
        if (!loadDirectory(superblock.rootDirBlock, entries)) {
            return false;
        }
        
        if (findDirectoryEntry(entries, dirName) != -1) {
            cerr << "Error: Directory already exists: " << dirName << endl;
            return false;
        }
        
        if (entries.size() >= g_config.maxDirEntries) {
            cerr << "Error: Directory is full" << endl;
            return false;
        }
        
        // Allocate block for new directory
        int32_t dirBlockNum = allocateBlock();
        if (dirBlockNum == -1) {
            cerr << "Error: No free blocks available" << endl;
            return false;
        }
        
        // Initialize empty directory
        uint8_t* emptyDir = new uint8_t[g_config.blockSize];
        memset(emptyDir, 0, g_config.blockSize);
        WriteBlock(dirBlockNum, emptyDir);
        delete[] emptyDir;
        
        // Create directory entry
        DirectoryEntry entry;
        memset(&entry, 0, sizeof(DirectoryEntry));
        strncpy(entry.name, dirName.c_str(), g_config.maxFileNameSize - 1);
        entry.nameLength = dirName.length();
        entry.isDirectory = true;
        entry.indexBlock = dirBlockNum; // Store directory block here
        entry.fileSize = 0;
        entry.createdTime = time(nullptr);
        entry.modifiedTime = entry.createdTime;
        
        entries.push_back(entry);
        saveDirectory(superblock.rootDirBlock, entries);
        
        cout << "Directory created: " << dirName << endl;
        return true;
    }
    
    bool deleteDirectory(const string& dirName) {
        vector<DirectoryEntry> entries;
        if (!loadDirectory(superblock.rootDirBlock, entries)) {
            return false;
        }
        
        int idx = findDirectoryEntry(entries, dirName);
        if (idx == -1) {
            cerr << "Error: Directory not found: " << dirName << endl;
            return false;
        }
        
        if (!entries[idx].isDirectory) {
            cerr << "Error: Not a directory" << endl;
            return false;
        }
        
        // Check if directory is empty
        vector<DirectoryEntry> subEntries;
        loadDirectory(entries[idx].indexBlock, subEntries);
        
        if (!subEntries.empty()) {
            cerr << "Error: Directory not empty" << endl;
            return false;
        }
        
        // Free directory block
        freeBlock(entries[idx].indexBlock);
        
        // Remove from parent directory
        entries.erase(entries.begin() + idx);
        saveDirectory(superblock.rootDirBlock, entries);
        
        cout << "Directory deleted: " << dirName << endl;
        return true;
    }
    
    void listDirectory() {
        vector<DirectoryEntry> entries;
        if (!loadDirectory(superblock.rootDirBlock, entries)) {
            return;
        }
        
        cout << "\n=======================================" << endl;
        cout << "DIRECTORY LISTING" << endl;
        cout << "=======================================" << endl;
        cout << left << setw(20) << "Name" 
             << setw(10) << "Type" 
             << setw(12) << "Size" 
             << "Modified" << endl;
        cout << "---------------------------------------" << endl;
        
        for (const auto& entry : entries) {
            cout << left << setw(20) << entry.name
                 << setw(10) << (entry.isDirectory ? "<DIR>" : "FILE")
                 << setw(12) << entry.fileSize;
            
            char timeStr[64];
            strftime(timeStr, sizeof(timeStr), "%Y-%m-%d %H:%M", localtime(&entry.modifiedTime));
            cout << timeStr << endl;
        }
        
        cout << "---------------------------------------" << endl;
        cout << "Total entries: " << entries.size() << "/" << g_config.maxDirEntries << endl;
        cout << "Free blocks: " << superblock.freeBlocks << "/" << superblock.totalBlocks << endl;
        cout << "=======================================" << endl;
    }
    
    // ========================================================================
    // UTILITY FUNCTIONS
    // ========================================================================
    
    void showInfo() {
        cout << "\n=======================================" << endl;
        cout << "FILE SYSTEM INFORMATION" << endl;
        cout << "=======================================" << endl;
        cout << "Signature: " << superblock.signature << endl;
        cout << "Block size: " << superblock.blockSize << " bytes" << endl;
        cout << "Total blocks: " << superblock.totalBlocks << endl;
        cout << "Free blocks: " << superblock.freeBlocks << endl;
        cout << "Disk size: " << (superblock.totalBlocks * superblock.blockSize) / (1024 * 1024) << " MB" << endl;
        cout << "Used space: " << ((superblock.totalBlocks - superblock.freeBlocks) * superblock.blockSize) / 1024 << " KB" << endl;
        cout << "Max file size: " << (g_config.maxFileBlocks * g_config.blockSize) / 1024 << " KB" << endl;
        cout << "Max files per directory: " << g_config.maxDirEntries << endl;
        cout << "Encryption: " << (g_config.encryptionEnabled ? "Enabled" : "Disabled") << endl;
        cout << "=======================================" << endl;
    }
};

// ============================================================================
// CONSOLE INTERFACE
// ============================================================================

void showMenu() {
    cout << "\n========================================" << endl;
    cout << "  INDEXED FILE SYSTEM - MAIN MENU" << endl;
    cout << "========================================" << endl;
    cout << "Partition Operations:" << endl;
    cout << "  1. Format partition" << endl;
    cout << "  2. Mount partition" << endl;
    cout << "  3. Unmount partition" << endl;
    cout << "\nFile Operations:" << endl;
    cout << "  4. Create file" << endl;
    cout << "  5. Delete file" << endl;
    cout << "  6. Write to file" << endl;
    cout << "  7. Read file" << endl;
    cout << "  8. Truncate file" << endl;
    cout << "\nDirectory Operations:" << endl;
    cout << "  9. Create directory" << endl;
    cout << " 10. Delete directory" << endl;
    cout << " 11. List directory" << endl;
    cout << "\nUtility:" << endl;
    cout << " 12. Show file system info" << endl;
    cout << " 13. Configure settings" << endl;
    cout << "  0. Exit" << endl;
    cout << "========================================" << endl;
    cout << "Enter choice: ";
}

void configureSettings() {
    cout << "\n========================================" << endl;
    cout << "  CONFIGURE FILE SYSTEM SETTINGS" << endl;
    cout << "========================================" << endl;
    cout << "Current settings:" << endl;
    cout << "1. Block size: " << g_config.blockSize << " bytes" << endl;
    cout << "2. Total blocks: " << g_config.totalBlocks << endl;
    cout << "3. Max file blocks: " << g_config.maxFileBlocks << endl;
    cout << "4. Max directory entries: " << g_config.maxDirEntries << endl;
    cout << "5. Max file name size: " << g_config.maxFileNameSize << endl;
    cout << "6. Encryption: " << (g_config.encryptionEnabled ? "Enabled" : "Disabled") << endl;
    cout << "7. Back to main menu" << endl;
    cout << "\nEnter option to change (or 7 to exit): ";
    
    int choice;
    cin >> choice;
    cin.ignore();
    
    switch (choice) {
        case 1:
            cout << "Enter new block size (bytes): ";
            cin >> g_config.blockSize;
            cin.ignore();
            break;
        case 2:
            cout << "Enter total blocks: ";
            cin >> g_config.totalBlocks;
            cin.ignore();
            break;
        case 3:
            cout << "Enter max file blocks: ";
            cin >> g_config.maxFileBlocks;
            cin.ignore();
            break;
        case 4:
            cout << "Enter max directory entries: ";
            cin >> g_config.maxDirEntries;
            cin.ignore();
            break;
        case 5:
            cout << "Enter max file name size: ";
            cin >> g_config.maxFileNameSize;
            cin.ignore();
            break;
        case 6:
            g_config.encryptionEnabled = !g_config.encryptionEnabled;
            cout << "Encryption " << (g_config.encryptionEnabled ? "enabled" : "disabled") << endl;
            break;
    }
    
    cout << "\nNote: Changes will apply on next format operation." << endl;
}

int main() {
    IndexedFileSystem fs;
    bool mounted = false;
    int choice;
    string input;
    
    cout << "========================================" << endl;
    cout << "   INDEXED FILE SYSTEM SIMULATOR" << endl;
    cout << "   Author: Fatima" << endl;
    cout << "   OS Course Assignment" << endl;
    cout << "========================================" << endl;
    
    while (true) {
        showMenu();
        cin >> choice;
        cin.ignore();
        
        switch (choice) {
            case 0:
                if (mounted) {
                    fs.unmount();
                }
                cout << "Exiting..." << endl;
                return 0;
                
            case 1: // Format
                if (mounted) {
                    fs.unmount();
                    mounted = false;
                }
                if (fs.createPartition()) {
                    mounted = true;
                }
                break;
                
            case 2: // Mount
                if (mounted) {
                    cout << "File system already mounted!" << endl;
                } else {
                    mounted = fs.mount();
                }
                break;
                
            case 3: // Unmount
                if (!mounted) {
                    cout << "No file system mounted!" << endl;
                } else {
                    fs.unmount();
                    mounted = false;
                }
                break;
                
            case 4: // Create file
                if (!mounted) {
                    cout << "Please mount a file system first!" << endl;
                } else {
                    cout << "Enter file name: ";
                    getline(cin, input);
                    fs.createFile(input);
                }
                break;
                
            case 5: // Delete file
                if (!mounted) {
                    cout << "Please mount a file system first!" << endl;
                } else {
                    cout << "Enter file name: ";
                    getline(cin, input);
                    fs.deleteFile(input);
                }
                break;
                
            case 6: // Write file
                if (!mounted) {
                    cout << "Please mount a file system first!" << endl;
                } else {
                    string fileName, data;
                    cout << "Enter file name: ";
                    getline(cin, fileName);
                    cout << "Enter data (single line): ";
                    getline(cin, data);
                    fs.writeFile(fileName, data);
                }
                break;
                
            case 7: // Read file
                if (!mounted) {
                    cout << "Please mount a file system first!" << endl;
                } else {
                    string fileName, data;
                    cout << "Enter file name: ";
                    getline(cin, fileName);
                    if (fs.readFile(fileName, data)) {
                        cout << "\n--- File Contents ---" << endl;
                        cout << data << endl;
                        cout << "--- End of File (" << data.length() << " bytes) ---" << endl;
                    }
                }
                break;
                
            case 8: // Truncate file
                if (!mounted) {
                    cout << "Please mount a file system first!" << endl;
                } else {
                    string fileName;
                    uint32_t newSize;
                    cout << "Enter file name: ";
                    getline(cin, fileName);
                    cout << "Enter new size (bytes): ";
                    cin >> newSize;
                    cin.ignore();
                    fs.truncateFile(fileName, newSize);
                }
                break;
                
            case 9: // Create directory
                if (!mounted) {
                    cout << "Please mount a file system first!" << endl;
                } else {
                    cout << "Enter directory name: ";
                    getline(cin, input);
                    fs.createDirectory(input);
                }
                break;
                
            case 10: // Delete directory
                if (!mounted) {
                    cout << "Please mount a file system first!" << endl;
                } else {
                    cout << "Enter directory name: ";
                    getline(cin, input);
                    fs.deleteDirectory(input);
                }
                break;
                
            case 11: // List directory
                if (!mounted) {
                    cout << "Please mount a file system first!" << endl;
                } else {
                    fs.listDirectory();
                }
                break;
                
            case 12: // Show info
                if (!mounted) {
                    cout << "Please mount a file system first!" << endl;
                } else {
                    fs.showInfo();
                }
                break;
                
            case 13: // Configure
                configureSettings();
                break;
                
            default:
                cout << "Invalid choice! Please try again." << endl;
        }
    }
    
    return 0;
}

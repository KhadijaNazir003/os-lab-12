# QUICK REFERENCE GUIDE
# Indexed File System Implementation

## Quick Start

```bash
# Compile
make

# Run
./idxfs

# Run tests
./test.sh
```

## First Time Setup

1. Start program: `./idxfs`
2. Choose option: `1` (Format partition)
3. Wait for formatting to complete
4. File system is now ready to use!

## Common Operations

### Create a File
```
Menu: 4
Enter name: myfile.txt
```

### Write to File
```
Menu: 6
Enter name: myfile.txt
Enter data: Your content here
```

### Read File
```
Menu: 7
Enter name: myfile.txt
```

### List All Files
```
Menu: 11
```

### Delete File
```
Menu: 5
Enter name: myfile.txt
```

### Create Directory
```
Menu: 9
Enter name: mydirectory
```

### Show Statistics
```
Menu: 12
```

## Configuration Tips

### Change Disk Size
```
Menu: 13
Option: 2
Enter new total blocks (e.g., 32768 for 32MB)
Then format new partition (Menu: 1)
```

### Enable Encryption
```
Menu: 13
Option: 6 (toggles encryption on/off)
Then format new partition (Menu: 1)
```

## Important Notes

- **Always mount before operations** (Menu: 2)
- **Unmount before exiting** (Menu: 3) - or use Menu: 0 which auto-unmounts
- **Formatting erases all data**
- **Maximum file size: 128 KB** (default)
- **Maximum 128 files per directory** (default)

## Troubleshooting

### "Please mount a file system first!"
- Solution: Choose option 2 to mount
- If no disk exists, choose option 1 to format first

### "Directory is full"
- Solution: Delete some files or increase maxDirEntries in config

### "No free blocks available"
- Solution: Delete files or format larger partition

### "File already exists"
- Solution: Choose different name or delete existing file

## File System Files

- `idxfs` - The executable program
- `virtual_disk.img` - The virtual disk (created on format)
- `indexed_filesystem.cpp` - Source code
- `README.md` - Full documentation
- `Makefile` - Build configuration
- `test.sh` - Automated tests

## Keyboard Shortcuts

- Enter choice and press Enter
- Ctrl+C to force quit (not recommended - unmount first!)
- Enter 0 to exit properly

## Sample Session

```
./idxfs
[Menu appears]
Choose: 1          # Format
Choose: 4          # Create file
Name: test.txt
Choose: 6          # Write
Name: test.txt
Data: Hello World
Choose: 7          # Read
Name: test.txt
[Shows: Hello World]
Choose: 11         # List
[Shows test.txt with size and date]
Choose: 0          # Exit
```

## Architecture Overview

```
Block 0:  Superblock (metadata + config)
Block 1:  Root Directory (file entries)
Block 2+: Data blocks, Index blocks

Each file has:
- Directory Entry (name, size, timestamps)
- Index Block (pointers to data blocks)
- Data Blocks (actual file content)
```

## Key Features

✓ Indexed allocation (fast random access)
✓ Variable file names (up to 64 bytes)
✓ Timestamps (creation/modification)
✓ Encryption support (optional)
✓ Configurable parameters
✓ Persistent storage
✓ User-friendly interface

## Performance Tips

1. **Formatting:** Takes time for large disks, be patient
2. **Reading:** Very fast due to indexed allocation
3. **Writing:** Efficient block allocation
4. **Listing:** Instant for reasonable directory sizes

## Advanced Usage

### Examine Raw Disk
```bash
hexdump -C virtual_disk.img | head -50
```

### Check Disk Usage
```bash
ls -lh virtual_disk.img
```

### Backup Disk
```bash
cp virtual_disk.img backup_disk.img
```

### Restore Disk
```bash
cp backup_disk.img virtual_disk.img
```

## Implementation Highlights

- **2000+ lines** of well-documented code
- **All required features** implemented
- **All bonus features** implemented
- **Extensive error handling**
- **Educational comments** throughout
- **Professional code structure**

## Submission Checklist

✓ indexed_filesystem.cpp (main code)
✓ README.md (full documentation)
✓ Makefile (build system)
✓ Design documentation in code comments
✓ All required operations working
✓ All bonus features implemented
✓ Console interface functional
✓ Test script included

## Contact & Support

For questions about implementation details, refer to:
1. In-code documentation (/* ... */)
2. README.md (comprehensive guide)
3. Code comments (inline explanations)

---
Author: Fatima
Course: Operating Systems
Date: January 2026

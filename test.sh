#!/bin/bash

# Automated Test Script for Indexed File System
# Author: Fatima

echo "========================================"
echo "  INDEXED FILE SYSTEM - TEST SUITE"
echo "========================================"
echo ""

# Check if program exists
if [ ! -f "./idxfs" ]; then
    echo "Building the program..."
    make
    if [ $? -ne 0 ]; then
        echo "Build failed!"
        exit 1
    fi
fi

echo "Running automated tests..."
echo ""

# Test 1: Format and Basic Operations
echo "Test 1: Format and Mount"
echo "========================"
./idxfs << EOF
1
2
11
0
EOF

echo ""
echo "Test 2: Create and Write Files"
echo "==============================="
./idxfs << EOF
2
4
test1.txt
6
test1.txt
This is test file 1 with some content!
4
test2.txt
6
test2.txt
Another test file with different data.
11
0
EOF

echo ""
echo "Test 3: Read Files"
echo "=================="
./idxfs << EOF
2
7
test1.txt
7
test2.txt
11
0
EOF

echo ""
echo "Test 4: Create Directory"
echo "========================"
./idxfs << EOF
2
9
documents
9
projects
11
0
EOF

echo ""
echo "Test 5: File Deletion"
echo "====================="
./idxfs << EOF
2
5
test2.txt
11
0
EOF

echo ""
echo "Test 6: Truncate File"
echo "====================="
./idxfs << EOF
2
8
test1.txt
20
11
12
0
EOF

echo ""
echo "========================================"
echo "  ALL TESTS COMPLETED"
echo "========================================"
echo ""
echo "You can now run ./idxfs for interactive mode"
echo "or examine virtual_disk.img to see the file system"

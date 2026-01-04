# Makefile for Indexed File System
# Author: Fatima

CXX = g++
CXXFLAGS = -std=c++11 -Wall -Wextra
TARGET = idxfs
SOURCE = indexed_filesystem.cpp

# Default target
all: $(TARGET)

# Build the executable
$(TARGET): $(SOURCE)
	@echo "Compiling Indexed File System..."
	$(CXX) $(CXXFLAGS) -o $(TARGET) $(SOURCE)
	@echo "Build successful! Run with: ./$(TARGET)"

# Optimized build
release: CXXFLAGS += -O2
release: clean $(TARGET)
	@echo "Optimized build complete!"

# Debug build
debug: CXXFLAGS += -g -DDEBUG
debug: clean $(TARGET)
	@echo "Debug build complete!"

# Clean build artifacts
clean:
	@echo "Cleaning build artifacts..."
	rm -f $(TARGET)
	rm -f virtual_disk.img
	@echo "Clean complete!"

# Clean only the disk image
clean-disk:
	@echo "Removing virtual disk image..."
	rm -f virtual_disk.img
	@echo "Disk image removed!"

# Run the program
run: $(TARGET)
	./$(TARGET)

# Show help
help:
	@echo "Indexed File System - Makefile Help"
	@echo "===================================="
	@echo "Available targets:"
	@echo "  make           - Build the program (default)"
	@echo "  make release   - Build optimized version"
	@echo "  make debug     - Build with debug symbols"
	@echo "  make clean     - Remove all build artifacts and disk"
	@echo "  make clean-disk- Remove only virtual disk image"
	@echo "  make run       - Build and run the program"
	@echo "  make help      - Show this help message"
	@echo ""
	@echo "Usage example:"
	@echo "  make && ./idxfs"

.PHONY: all release debug clean clean-disk run help

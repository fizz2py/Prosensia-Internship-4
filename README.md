# Legacy Engine Memory Management Refactoring (Day 4)

## Overview

This project focuses on debugging and refactoring a legacy C++ application with modern memory management techniques. The objective was to eliminate unsafe manual memory handling while preserving the original business logic and program output.

## Objectives

- Identify and fix memory leaks
- Remove unsafe manual memory management
- Replace raw pointers with smart pointers
- Apply RAII (Resource Acquisition Is Initialization)
- Compile with strict warning flags
- Enable AddressSanitizer for memory error detection
- Configure the project using CMake

## Features

- Refactored legacy memory architecture
- Uses `std::unique_ptr` for exclusive ownership
- Automatic resource cleanup through RAII
- Preserves original functionality and output
- CMake build configuration
- Compatible with AddressSanitizer

## Project Structure

```
.
├── legacyEngine.cpp              # Original legacy implementation
├── legacyengine_Patched.cpp      # Refactored implementation
├── CMakeLists.txt                # Build configuration
└── README.md
```

## Build Instructions

### Configure

```bash
mkdir build
cd build
cmake ..
```

### Build

```bash
cmake --build .
```

### Run

```bash
./legacy_engine
```

## Tools Used

- C++
- CMake
- LLVM Clang
- AddressSanitizer
- Git & GitHub
- Visual Studio Code

## Concepts Demonstrated

- Smart Pointers
- RAII
- Dynamic Memory Management
- Memory Leak Prevention
- Modern C++ Best Practices
- AddressSanitizer Integration

## Author

**Fiza**

Prosensia Internship – Day 4

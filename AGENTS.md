# Hospital Appointment Scheduler — Solo Agent Instructions

## Project Overview
A modular C++ console application for managing hospital patients, doctor schedules, walk-in queues, emergency triage, file persistence, and undoable actions. Built from scratch using custom data structures.

## Directory Structure
Keep code strictly modular—never dump logic into `main.cpp`:
- `include/` — Header files (`.h`) for models, data structures, and system controllers
- `src/` — Implementations (`.cpp`) and `main.cpp` (CLI menu only)
- `tests/` — Standalone test drivers (e.g., `test_<module>.cpp`, `test_m3.cpp`)
- `data/` — Persistent storage files managed by `FileManager`
- `build/` — Compiled `.exe` binaries (do not commit)

## Build & Run Commands (Windows PowerShell)
Ensure `build/` exists before compiling:
- Create build dir: `New-Item -ItemType Directory -Force -Path build | Out-Null`
- Full build: `g++ -std=c++17 -Wall -Wextra -g -Iinclude src/*.cpp -o build/scheduler.exe`
- Run app: `.\build\scheduler.exe`
- Module / multi-module test build: `g++ -std=c++17 -Wall -Wextra -g -Iinclude tests/test_<name>.cpp src/<dep1>.cpp [src/<dep2>.cpp ...] -o build/test_<name>.exe`
  - Example (`test_m3.cpp`): `g++ -std=c++17 -Wall -Wextra -g -Iinclude tests/test_m3.cpp src/WalkInQueue.cpp src/UndoStack.cpp -o build/test_m3.exe`
- Run test: `.\build\test_<name>.exe`
- Always compile and verify zero warnings/errors after any edit.

## Core Modules & Data Structures
Use the existing repo classes and custom implementations (no STL container replacements):
1. **WalkInQueue:** Custom linked-list FIFO queue for walk-in patients.
2. **UndoStack:** Custom linked-list LIFO stack storing reversible actions.
3. **EmergencyHeap:** Custom binary heap backed by a dynamic array (`EmergencyCase* heap`).
4. **HashTable (`HashTable.h`):** Custom hash table for fast patient/record lookups.
5. **ScheduleBST (`ScheduleBST.h`):** Custom binary search tree for ordered appointment scheduling.
6. **FileManager (`FileManager.h`):** Handles reading/writing state to `data/`.
7. **HospitalSystem (`HospitalSystem.h`):** Top-level coordinator connecting all data structures and business logic.
8. **CLI (`main.cpp`):** Input validation and menu routing only—no direct data structure manipulation here.

## C++ Rules & Constraints
- **No STL shortcuts:** Do not replace custom queues, stacks, heaps, hash tables, or BSTs with `std::queue`, `std::stack`, `std::priority_queue`, `std::unordered_map`, `std::map`, `std::list`, or `std::vector` for core data structures. (`std::string`, `std::iostream`, and `std::fstream` are fine.)
- **Memory safety & Rule of Three:** Every `new` / `new[]` must have a matching `delete` / `delete[]`, with proper destructors (`~ClassName()`). For all classes owning raw pointers (`WalkInQueue`, `UndoStack`, `EmergencyHeap`, `HashTable`, `ScheduleBST`), explicitly `= delete` the copy constructor and copy assignment operator (or implement deep copies) to prevent accidental double-frees.
- **Defensive edge cases:** Handle empty structures, single-element removals (`head == tail`), heap resizing/underflow, null pointers, and invalid CLI input without crashing.
- **Header conventions:** Declarations in `include/*.h`, definitions in `src/*.cpp`. Match the existing `#ifndef ... #define ... #endif` include guard style used across `include/`.

## Solo Development Workflow
- **One module at a time:** Build and verify each module with its test driver before wiring it into `HospitalSystem` or `main.cpp`.
- **Plan before large edits:** Before modifying more than 2 files at once, list the files to be touched and the exact changes.
- **Git discipline:** Commit after each working, compiled module so there is always a clean rollback point.
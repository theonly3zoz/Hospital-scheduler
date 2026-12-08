---
name: cpp-ds-audit
description: Audits Hospital Scheduler custom C++ data structures for memory leaks, Rule of Three violations, and edge-case crashes. Use after editing WalkInQueue, UndoStack, EmergencyHeap, HashTable, or ScheduleBST.
---

# Hospital Scheduler C++ Audit

1. Verify zero STL container replacements (`std::vector`, `std::queue`, `std::stack`, `std::map`, `std::unordered_map`).
2. Check every `new` / `new[]` has a matching `delete` / `delete[]` in the destructor.
3. Confirm copy constructor and copy assignment are `= delete` (or deep-copied) on any class owning raw pointers.
4. Check boundary conditions: empty structure, single-element removal (`head == tail`), heap underflow/resize, and null pointers.
5. Compile the relevant test driver in PowerShell with `-Wall -Wextra` and run the `.exe` before reporting done.
# mini_mem

A lightweight, header-only C++ memory profiler for tracking heap allocations and detecting memory leaks.

## What It Does

- Tracks all heap allocations (`new`/`delete`)
- Automatically detects memory leaks on program exit
- Shows where allocations happen (file:line)
- Reports memory usage statistics
- Zero overhead when disabled

## What It Doesn't Track

- ❌ Stack allocations (local variables)
- ❌ `malloc`/`free` (only `new`/`delete`)
- ❌ Static/global variables

## Quick Start

1. **Copy `mini_mem.hpp` into your project**

2. **Include it in your code:**

```cpp
#include "mini_mem.hpp"

int main() {
    int* data = new int[1000];
    
    delete[] data;  // Good - no leak
    
    return 0;  // Prints: "No memory leaks detected! ✓"
}
```

## Example Output

### No Leaks
```
=== Memory Leak Check ===
No memory leaks detected! ✓
=========================
```

### With Leaks
```cpp
int main() {
    int* leak = new int[100];  // Forgot to delete
    return 0;
}
```

```
=== Memory Leak Check ===
1 leaked allocation(s) detected:

  main.cpp:2 (400 B)
=========================
```

## Profiling During Runtime

```cpp
#include "mini_mem.hpp"

int main() {
    int* a = new int[1000];
    float* b = new float[2000];
    
    minimem::print_snapshot();  // Shows current memory state
    
    delete[] a;
    delete[] b;
    return 0;
}
```

**Output:**
```
==================================================================
                    MEMORY PROFILE SNAPSHOT
                       2025-11-02 14:23:45
==================================================================

SUMMARY
--------
  Runtime:              00:00:01.234
  Current Usage:        12.00 KB
  Peak Usage:           12.00 KB
  Active Allocations:   2
  Peak Allocations:     2

ALLOCATION BREAKDOWN (Current Active)
--------------------------------------
  Source                                      Count   Total Size     Avg Size
  --------------------------------------------------------------------------------
  main.cpp:4                                      1       8.00 KB       8.00 KB
  main.cpp:5                                      1       4.00 KB       4.00 KB

==================================================================
```

## Disable for Release Builds

Add this **before** including mini_mem:

```cpp
#define MINI_MEM_ENABLED 0
#include "mini_mem.hpp"
```

Or compile with:
```bash
g++ -DMINI_MEM_ENABLED=0 -o myapp main.cpp
```

When disabled, there is **zero** performance overhead.

## Common Use Cases

### Debug Builds Only
```cpp
#ifdef DEBUG
    #define MINI_MEM_ENABLED 1
#else
    #define MINI_MEM_ENABLED 0
#endif
#include "mini_mem.hpp"
```

### Terminal/TUI Applications
For apps using alternate screen buffers (like ncurses), disable auto-reporting:

```cpp
#define MINI_MEM_ENABLED 0  // Or handle cleanup manually
#include "mini_mem.hpp"
```

Alternatively, call `print_snapshot()` before shutting down your terminal:

```cpp
minimem::print_snapshot();  // Before terminal cleanup
display.shutdown();
```

## API

### `minimem::print_snapshot()`
Prints current memory state - shows all active allocations grouped by source location.

**That's the only function you need!**

Leak detection happens automatically at program exit.

## Requirements

- C++17 or later

---
# 🍚 kacchiOS

A minimal, educational baremetal operating system designed for teaching OS fundamentals.

[![License](https://img.shields.io/badge/license-MIT-blue.svg)](LICENSE)
[![Build](https://img.shields.io/badge/build-passing-brightgreen.svg)]()
[![Platform](https://img.shields.io/badge/platform-x86-lightgrey.svg)]()

---

## 📖 Overview

kacchiOS is a simple, bare-metal operating system built from scratch for educational purposes. It demonstrates core OS concepts including memory management, process management, and CPU scheduling.

---

## ✨ Features

| Component           | Features                                                                     |
| ------------------- | ---------------------------------------------------------------------------- |
| **Memory Manager**  | Stack allocation (4KB/process), Heap allocation (First Fit), Deallocation    |
| **Process Manager** | PCB structure, Process table (16 max), 3 states (CURRENT, READY, TERMINATED) |
| **Scheduler**       | Round Robin policy, Configurable time quantum, Context switching             |
| **I/O**             | Serial port driver (COM1), Interactive shell                                 |

---

## 🚀 Quick Start

### Prerequisites

#### On Ubuntu/Debian (or WSL)

```bash
sudo apt-get update
sudo apt-get install build-essential qemu-system-x86 gcc-multilib
```

#### On Arch Linux

```bash
sudo pacman -S base-devel qemu gcc-multilib
```

#### On Windows

Use WSL (Windows Subsystem for Linux) with Ubuntu, then follow Ubuntu instructions.

### Build and Run

```bash
# Clone the repository
git clone https://github.com/yourusername/kacchiOS.git
cd kacchiOS

# Build the OS
make clean
make

# Run in QEMU
make run
```

### Expected Output

```
========================================
    kacchiOS - Minimal Baremetal OS
========================================
Hello from kacchiOS!

Initializing subsystems...

[Memory] Memory manager initialized
[Memory] Heap start: 0x0010A000, size: 4096 KB
[Memory] Stack start: 0x0050A000, slots: 32
[Process] Process manager initialized
[Process] Max processes: 16
[Scheduler] Initialized with Round Robin policy
[Scheduler] Time quantum: 10 ticks

========================================
       System Initialization Complete
========================================

[Shell] Interactive shell started.
[Shell] Commands: ps, mem, sched, help, demo, exit

kacchiOS>
```

---

## 💻 Shell Commands

| Command | Description                                      |
| ------- | ------------------------------------------------ |
| `help`  | Display available commands                       |
| `ps`    | Show process table with PIDs and states          |
| `mem`   | Display memory usage (heap and stack)            |
| `sched` | Show scheduler statistics                        |
| `demo`  | Create 3 demo processes (Demo-A, Demo-B, Demo-C) |
| `exit`  | Exit the shell                                   |

### Example Session

```
kacchiOS> help

Available commands:
  ps     - Show process table
  mem    - Show memory status
  sched  - Show scheduler statistics
  demo   - Run demo processes
  exit   - Exit shell
  help   - Show this help

kacchiOS> demo

Creating demo processes...
[Memory] Stack allocated for PID 2 at 0x0050C000
[Process] Created process 'Demo-A' with PID 2
[Memory] Stack allocated for PID 3 at 0x0050D000
[Process] Created process 'Demo-B' with PID 3
[Memory] Stack allocated for PID 4 at 0x0050E000
[Process] Created process 'Demo-C' with PID 4

=== Process Table ===
PID  State       Name
---  ----------  ----------------
 1   CURRENT     Shell <--
 2   READY       Demo-A
 3   READY       Demo-B
 4   READY       Demo-C
=====================
Total processes: 4, Ready: 3

kacchiOS> mem

=== Memory Status ===
Heap: 0 KB used, 1024 KB free
Stack: 4 slots used, 28 slots free
=====================

kacchiOS> exit
Shell exiting...
[Process] Terminating process 'Shell' (PID 1)
[Memory] Freeing all memory for PID 1
[Memory] Stack freed for PID 1
```

---

## 📁 Project Structure

```
kacchiOS/
├── boot.S           # Multiboot bootloader entry point (Assembly)
├── kernel.c         # Main kernel with shell and demo processes
├── memory.c         # Memory manager implementation
├── memory.h         # Memory manager interface
├── process.c        # Process manager implementation
├── process.h        # Process manager interface (PCB, states)
├── scheduler.c      # Round Robin scheduler implementation
├── scheduler.h      # Scheduler interface
├── asm_compat.h     # Inline assembly compatibility macros
├── serial.c         # Serial port driver (COM1)
├── serial.h         # Serial driver interface
├── string.c         # String utility functions (strlen, strcmp, strcpy)
├── string.h         # String utility interface
├── types.h          # Basic type definitions (uint32_t, etc.)
├── io.h             # Low-level I/O port operations (inb, outb)
├── link.ld          # Linker script
├── Makefile         # Build system
├── LICENSE          # MIT License
└── README.md        # This file
```

---

## 🏗️ Architecture

### Memory Layout

```
+------------------+ 0x00000000
|                  |
|  Reserved/BIOS   |
|                  |
+------------------+ 0x00100000 (1MB)
|                  |
|  Kernel Code     |
|  & Data          |
|                  |
+------------------+ ~0x0010A000 (Kernel End)
|                  |
|  HEAP            |  4MB (256 blocks × 4KB)
|  (Dynamic alloc) |
|                  |
+------------------+ ~0x0050A000
|                  |
|  STACK POOL      |  128KB (32 slots × 4KB)
|  (Process stacks)|
|                  |
+------------------+
```

### Process States

```
                    ┌─────────────┐
    process_create()│             │
    ───────────────►│    READY    │◄────────────┐
                    │             │             │
                    └──────┬──────┘             │
                           │                    │
                   schedule│                    │ yield/
                           ▼                    │ preempt
                    ┌─────────────┐             │
                    │             │             │
                    │   CURRENT   │─────────────┘
                    │             │
                    └──────┬──────┘
                           │
              process_exit()│
                           ▼
                    ┌─────────────┐
                    │             │
                    │ TERMINATED  │
                    │             │
                    └─────────────┘
```

### Process Control Block (PCB)

```c
typedef struct {
    uint32_t pid;               // Process ID
    ProcessState state;         // CURRENT, READY, TERMINATED
    CPUContext context;         // Saved CPU registers
    uint32_t stack_top;         // Top of stack pointer
    uint32_t stack_base;        // Base of stack
    void (*entry_point)(void);  // Entry function
    char name[32];              // Process name
    uint32_t priority;          // Priority level
    uint32_t time_slice;        // Remaining time quantum
    uint32_t total_runtime;     // Total CPU time used
} PCB;
```

---

## 🛠️ Build System

### Makefile Targets

| Command              | Description                                   |
| -------------------- | --------------------------------------------- |
| `make` or `make all` | Build kernel.elf                              |
| `make run`           | Run in QEMU (serial output only, no display)  |
| `make run-vga`       | Run in QEMU (with VGA window)                 |
| `make debug`         | Run in debug mode (GDB ready on port 1234)    |
| `make clean`         | Remove build artifacts (.o files, kernel.elf) |

### Compiler Flags

```makefile
CFLAGS = -m32 -ffreestanding -O2 -Wall -Wextra -nostdinc \
         -fno-builtin -fno-stack-protector -fno-omit-frame-pointer
```

---

## 📊 Implementation Details

### 1. Memory Manager

| Feature              | Implementation                       |
| -------------------- | ------------------------------------ |
| **Stack Allocation** | Fixed 4KB blocks, 32 slots available |
| **Heap Allocation**  | First Fit algorithm, 4KB block size  |
| **Deallocation**     | Automatic on process termination     |
| **Tracking**         | Per-process memory ownership via PID |

**Key Functions:**

- `memory_init()` - Initialize memory manager
- `stack_alloc(pid)` - Allocate stack for process
- `heap_alloc(size, pid)` - Allocate heap memory
- `memory_free_process(pid)` - Free all process memory

### 2. Process Manager

| Feature           | Implementation                         |
| ----------------- | -------------------------------------- |
| **Max Processes** | 16 concurrent processes                |
| **States**        | TERMINATED (0), READY (1), CURRENT (2) |
| **PCB Size**      | ~100 bytes per process                 |
| **Naming**        | Up to 32 character names               |

**Key Functions:**

- `process_init()` - Initialize process manager
- `process_create(name, entry, priority)` - Create new process
- `process_terminate(pid)` - Terminate process
- `process_exit()` - Current process exits

### 3. Scheduler

| Feature            | Implementation             |
| ------------------ | -------------------------- |
| **Policy**         | Round Robin                |
| **Time Quantum**   | 10 ticks (configurable)    |
| **Context Switch** | Full register save/restore |
| **Preemption**     | Voluntary (via yield)      |

**Key Functions:**

- `scheduler_init()` - Initialize scheduler
- `scheduler_start()` - Start first process
- `scheduler_yield()` - Voluntarily give up CPU
- `context_switch(next)` - Switch to another process

---

## 🧪 Testing Checklist

### Must Include (70%)

| Component       | Feature                 | Status |
| --------------- | ----------------------- | ------ |
| Memory Manager  | Stack allocation        | ✅     |
| Memory Manager  | Heap allocation         | ✅     |
| Process Manager | Process table           | ✅     |
| Process Manager | Process creation        | ✅     |
| Process Manager | State transition        | ✅     |
| Process Manager | Process termination     | ✅     |
| Scheduler       | Clear scheduling policy | ✅     |
| Scheduler       | Context switch          | ✅     |

### Good to Have (20%)

| Component       | Feature                   | Status |
| --------------- | ------------------------- | ------ |
| Memory Manager  | Stack deallocation        | ✅     |
| Memory Manager  | Heap deallocation         | ✅     |
| Process Manager | Utility functions         | ✅     |
| Scheduler       | Configurable time quantum | ✅     |

### Bonus (10%)

| Component       | Feature              | Status |
| --------------- | -------------------- | ------ |
| Memory Manager  | Optimized allocation | ❌     |
| Process Manager | More states          | ❌     |
| Process Manager | IPC                  | ❌     |
| Scheduler       | Aging                | ❌     |

---

## 🐛 Troubleshooting

### Common Issues

**1. QEMU not found**

```bash
# Install QEMU
sudo apt-get install qemu-system-x86
```

**2. GCC multilib not found**

```bash
# Install 32-bit support
sudo apt-get install gcc-multilib
```

**3. Permission denied**

```bash
# Make sure you have execute permissions
chmod +x Makefile
```

**4. WSL: Display not working**

```bash
# Use serial-only mode (default)
make run
# Or install X server for VGA display
```

---

## 📚 Learning Resources

- [OSDev Wiki](https://wiki.osdev.org/) - Comprehensive OS development guide
- [The Little OS Book](https://littleosbook.github.io/) - Practical OS development tutorial
- [Operating Systems: Three Easy Pieces](https://pages.cs.wisc.edu/~remzi/OSTEP/) - Free OS textbook
- [XINU OS](https://xinu.cs.purdue.edu/) - Educational OS similar to kacchiOS

---

## 👥 Team

**Team Name Format:** `Series_XX_Section_X_Group_XX`

---

## 📄 License

This project is licensed under the MIT License - see the [LICENSE](LICENSE) file for details.

---

## 🙏 Acknowledgments

- Based on the kacchiOS project by [farhan-shakib](https://github.com/farhan-shakib/kacchiOS)
- Inspired by educational operating systems like XINU and Minix
- Thanks to the OSDev community for their excellent documentation

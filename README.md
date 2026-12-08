# ⚡ StatusOS

**A custom operating system built from the ground up.**

StatusOS is an independent operating system development project, built using C and designed to run in QEMU. It uses the Limine bootloader and includes its own kernel, memory management systems, framebuffer console, command shell, and filesystem.

The project is currently in the **0.1.x development series**, focused on building the foundations of a functional operating system.

---

## 🖥️ Current Status

| Component                 | Status      |
| ------------------------- | ----------- |
| Limine Bootloader         | Implemented |
| Framebuffer Console       | Implemented |
| Keyboard Input            | Implemented |
| PS/2 Mouse                | Implemented |
| Native Shell              | Implemented |
| RAM Filesystem            | Implemented |
| Persistent IDE Filesystem | Implemented |
| Physical Memory Manager   | Implemented |
| Kernel Heap Allocator     | Implemented |
| Graphical Desktop         | Planned     |
| Networking and Wi-Fi      | Planned     |

**Current Version:** `0.1.9`

---

## ✨ Features

### Kernel & Boot

- Limine bootloader integration
- Custom kernel written in C
- x86-64 architecture
- Framebuffer-based output
- Kernel startup and initialisation
- QEMU virtual machine support

### Input & Console

- Native framebuffer console
- PS/2 keyboard driver
- Shift key support
- PS/2 mouse driver
- On-screen mouse cursor
- Interactive command-line shell

### Memory Management

- Physical Memory Manager (PMM)
- 4 KiB physical page allocation
- Physical page deallocation
- Higher Half Direct Map (HHDM) address translation
- Kernel heap allocator
- Dynamic memory allocation
- Memory block splitting and merging
- Heap memory reuse

### Filesystem & Storage

- RAM-based filesystem
- Persistent filesystem backed by a virtual IDE disk
- File and directory creation
- Directory navigation
- File reading and writing
- File deletion
- Persistent data across QEMU reboots

---

## 🧠 Memory Architecture

StatusOS uses multiple layers of memory management.

```text
Physical RAM
    │
    ▼
Physical Memory Manager
    │
    ├── Allocates physical pages
    └── Frees physical pages
    │
    ▼
Kernel Heap
    │
    ├── Allocates smaller memory blocks
    ├── Reuses freed memory
    └── Combines free blocks
    │
    ▼
Kernel Components
```

The Physical Memory Manager handles physical memory in **4 KiB pages**.

The kernel heap builds on top of the PMM, allowing kernel components to request smaller amounts of memory without needing to allocate an entire page for every object.

---

## 📂 Filesystem

StatusOS includes both temporary and persistent storage.

- **RAM filesystem:** Stores files and directories in memory.
- **Persistent filesystem:** Uses a virtual IDE disk, allowing data to survive kernel and QEMU restarts.

The persistent disk is stored separately from the kernel ISO, keeping user data independent of the operating system build.

---

## 🛠️ Building StatusOS

StatusOS is built on Windows using a custom PowerShell build script.

### Requirements

- Windows
- Clang
- LLD
- xorriso
- Limine
- QEMU

Ensure the tool paths in `build.ps1` match your installation.

### Build and Run

Open PowerShell in the StatusOS project directory:

```powershell
.\build.ps1 -Run
```

This automatically:

1. Compiles the kernel source files
2. Links the kernel ELF
3. Copies the kernel into the ISO directory
4. Creates the bootable ISO
5. Installs Limine
6. Launches StatusOS in QEMU

### Build Without Running

```powershell
.\build.ps1
```

The ISO is generated without launching QEMU.

---

## ⌨️ Shell Commands

StatusOS includes a native command shell with filesystem, system, and utility commands.

| Command   | Description                         |
| --------- | ----------------------------------- |
| `help`    | Displays available commands         |
| `clear`   | Clears the console                  |
| `version` | Displays the kernel version         |
| `sysinfo` | Displays system information         |
| `meminfo` | Displays memory information         |
| `about`   | Displays information about StatusOS |
| `ls`      | Lists directory contents            |
| `dir`     | Lists directory contents            |
| `pwd`     | Displays the current directory      |
| `tree`    | Displays a directory tree           |
| `cd`      | Changes the current directory       |
| `mkdir`   | Creates a directory                 |
| `touch`   | Creates a file                      |
| `cat`     | Displays file contents              |
| `rm`      | Removes a file                      |
| `rmdir`   | Removes a directory                 |
| `write`   | Writes text to a file               |
| `append`  | Appends text to a file              |
| `print`   | Prints text to the console          |
| `exit`    | Exits the shell session             |

---

## 🚀 Development Roadmap

StatusOS is being developed incrementally, with each release adding another layer of operating system functionality.

The **0.1.x series** focuses on kernel foundations, including memory management, storage, input, and system infrastructure.

The planned **0.2.0 milestone** represents the transition from a shell-based kernel project toward a more complete operating system, with meaningful graphical and networking foundations.

Future development may include:

- Graphical user interface
- Improved hardware support
- Networking and Wi-Fi
- Kernel task and process foundations
- Expanded system utilities
- More advanced filesystem functionality

---

## 📌 Project Information

- **Project:** StatusOS
- **Version:** 0.1.9
- **Language:** C
- **Architecture:** x86-64
- **Bootloader:** Limine
- **Emulator:** QEMU
- **Platform:** Windows development environment

StatusOS is developed independently from the StatusPhoneOS repository.

---

_Built from the ground up, one kernel milestone at a time._

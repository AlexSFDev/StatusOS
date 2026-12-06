# StatusOS

**StatusOS** is a custom operating system developed as part of the StatusPhoneOS project.

Currently, StatusOS runs in QEMU using the Limine bootloader and features a framebuffer console, keyboard input, PS/2 mouse support, and a native command shell.

## Features

- Limine bootloader integration
- Framebuffer graphics
- PS/2 keyboard with Shift support
- PS/2 mouse and cursor
- Native shell commands
- System information
- QEMU support

## Building and Running

StatusOS is built using Clang, LLD, xorriso, Limine, and QEMU on Windows.

Make sure these tools are installed and their paths match those configured in `build.ps1`.

Open PowerShell in the StatusOS project directory and run:

```powershell
.\build.ps1 -Run
```

This automatically:

1. Compiles the kernel
2. Links the kernel
3. Creates the bootable ISO
4. Installs Limine
5. Launches StatusOS in QEMU

To compile without launching QEMU:

```powershell
.\build.ps1
```

## Shell Commands

```text
help
clear
version
sysinfo
about
```

## Project

StatusOS is part of the **StatusPhoneOS** project.

Version: **0.1.4**

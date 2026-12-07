# StatusOS

**StatusOS** is a custom operating system developed as part of the StatusPhoneOS project.

Currently, StatusOS runs in QEMU using the Limine bootloader. It features a framebuffer console, keyboard input, PS/2 mouse support, a native command shell, and a persistent filesystem backed by a virtual IDE disk.

## Features

- Limine bootloader integration
- Framebuffer graphics and console
- PS/2 keyboard with Shift support
- PS/2 mouse and cursor
- Native command shell
- System information
- RAM and persistent disk filesystem
- Persistent storage across reboots
- Directory and file management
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
meminfo
about
ls
dir
pwd
tree
cd
mkdir
touch
cat
rm
rmdir
write
append
print
exit
```

## Project

StatusOS is not part of the **StatusPhoneOS** project.

Version: **0.1.6**

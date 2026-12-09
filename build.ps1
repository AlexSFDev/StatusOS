param(
    [switch]$Run
)

$ErrorActionPreference = "Stop"

$Clang = "C:\Program Files\LLVM\bin\clang.exe"
$Linker = "C:\Program Files\LLVM\bin\ld.lld.exe"
$Xorriso = "C:\msys64\usr\bin\xorriso.exe"
$Limine = ".\build\limine\limine-binary\limine-tool-windows-x86\limine.exe"
$QEMU = "C:\Program Files\qemu\qemu-system-x86_64.exe"

function Invoke-StatusOSCommand {
    param(
        [string]$Program,
        [string[]]$Arguments
    )

    & $Program @Arguments

    if ($LASTEXITCODE -ne 0) {
        throw "Build failed: $Program"
    }
}

$Common = @(
    "--target=x86_64-unknown-none-elf",
    "-ffreestanding",
    "-fno-stack-protector",
    "-fno-pic",
    "-mno-red-zone",
    "-mcmodel=kernel",
    "-O2",
    "-Wall",
    "-Wextra"
)

Write-Host "Compiling StatusOS..."

Invoke-StatusOSCommand $Clang ($Common + @("-Iboot", "-c", "kernel\Main.c", "-o", "build\Main.o"))
Invoke-StatusOSCommand $Clang ($Common + @("-c", "drivers\Keyboard.c", "-o", "build\Keyboard.o"))
Invoke-StatusOSCommand $Clang ($Common + @("-c", "drivers\Mouse.c", "-o", "build\Mouse.o"))
Invoke-StatusOSCommand $Clang ($Common + @("-c", "shell\Shell.c", "-o", "build\Shell.o"))
Invoke-StatusOSCommand $Clang ($Common + @("-c", "system\SystemInfo.c", "-o", "build\SystemInfo.o"))
Invoke-StatusOSCommand $Clang ($Common + @("-c", "system\FileSystem.c", "-o", "build\FileSystem.o"))
Invoke-StatusOSCommand $Clang ($Common + @("-c", "drivers\ATA.c", "-o", "build\ATA.o"))
Invoke-StatusOSCommand $Clang ($Common + @("-c", "system\Memory.c", "-o", "build\Memory.o"))
Invoke-StatusOSCommand $Clang ($Common + @("-c", "system\PhysicalMemory.c", "-o", "build\PhysicalMemory.o"))
Invoke-StatusOSCommand $Clang ($Common + @("-c", "system\Heap.c", "-o", "build\Heap.o"))
Invoke-StatusOSCommand $Clang ($Common + @("-mgeneral-regs-only", "-c", "kernel\Interrupts.c", "-o", "build\Interrupts.o"))
Invoke-StatusOSCommand $Clang ($Common + @("-mgeneral-regs-only", "-c", "drivers\Timer.c", "-o", "build\Timer.o"))
Invoke-StatusOSCommand $Clang ($Common + @("-c", "desktop\Desktop.c", "-o", "build\Desktop.o"))

Write-Host "Linking kernel..."

Invoke-StatusOSCommand $Linker @(
    "-flavor", "gnu",
    "-T", "kernel\Linker.ld",
    "-nostdlib",
    "-static",
    "-o", "build\kernel.elf",
    "build\Main.o",
    "build\Keyboard.o",
    "build\Mouse.o",
    "build\Shell.o",
    "build\SystemInfo.o",
    "build\FileSystem.o",
    "build\ATA.o",
    "build\Memory.o",
    "build\PhysicalMemory.o",
    "build\Heap.o",
    "build\Interrupts.o",
    "build\Timer.o",
    "build\Desktop.o"
)

Write-Host "Copying kernel..."
Copy-Item "build\kernel.elf" "build\iso-root\kernel.elf" -Force

Write-Host "Creating ISO..."

Invoke-StatusOSCommand $Xorriso @(
    "-as", "mkisofs",
    "-R", "-r", "-J",
    "-b", "limine-bios-cd.bin",
    "-no-emul-boot",
    "-boot-load-size", "4",
    "-boot-info-table",
    "--efi-boot", "limine-uefi-cd.bin",
    "-efi-boot-part",
    "--efi-boot-image",
    "--protective-msdos-label",
    "-o", "build\StatusOS-0.2.0.iso",
    "build\iso-root"
)

Write-Host "Installing Limine..."

Invoke-StatusOSCommand $Limine @(
    "bios-install",
    "build\StatusOS-0.2.0.iso"
)

Write-Host "BUILD SUCCESSFUL: StatusOS 0.2.0"

if ($Run) {
    Write-Host "Booting StatusOS in QEMU..."

    $DiskImage = "build\StatusOS-data.img"

    if (!(Test-Path $DiskImage)) {
        Write-Host "Creating StatusOS virtual disk..."

        $Stream = [System.IO.File]::Create($DiskImage)
        $Stream.SetLength(16MB)
        $Stream.Dispose()
    }

    Invoke-StatusOSCommand $QEMU @(
        "-no-reboot",
        "-no-shutdown",
        "-boot", "order=d",
        "-cdrom", "build\StatusOS-0.2.0.iso",
        "-drive", "file=build\StatusOS-data.img,format=raw,if=ide,index=0",
        "-m", "512M",
        "-display", "sdl",
        "-full-screen"
    )
}

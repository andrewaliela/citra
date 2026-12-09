![CI](https://github.com/andrewaliela/citra/actions/workflows/ci.yml/badge.svg)
![Release](https://github.com/andrewaliela/citra/actions/workflows/release.yml/badge.svg)

# CitraOS

A minimal, freestanding x86 (i686) kernel and interactive shell written in
C++17 and NASM assembly. It boots from a GRUB Multiboot image under QEMU and
provides a small set of kernel facilities: descriptor tables, CPU exception
handling, a bitmap heap allocator, a callback task registry, a flat in-memory
filesystem, a signature-based file scanner and a text shell.

![CitraOS shell running in QEMU](assets/screenshot.png)

**Status: research prototype.** CitraOS is an independent systems engineering
project, not a general-purpose operating system, a security product or a
hardened platform. The limits below are real and deliberate.

**Not affiliated with the Citra emulator.** The similar name is coincidental.
This project is unrelated to the Citra Nintendo 3DS emulator or its
maintainers.

## What this is

The kernel, the Multiboot boot handoff, the GDT and IDT, the heap allocator,
the callback task registry, the in-memory filesystem and the shell are original
work written for this project. The build does not vendor another kernel. It
stands on GRUB and the Multiboot specification for boot, and on a standard
`i686-elf` cross compiler toolchain, NASM and CMake for the build.

It is small: **3,166 lines across 29 files in `src/`** (C++, headers, NASM and
the linker script), with no third-party runtime code in the kernel.

## Architecture

```
GRUB (Multiboot)
  └─ src/boot/boot.asm            entry, GDT load, stack, call kernel_main
       └─ src/kernel/kernel.cpp   serial, screen, memory, tasks, IDT/PIC/PIT,
                                  filesystem, signature DB, shell
```

| Path | Responsibility |
|---|---|
| `src/boot/boot.asm`, `src/linker.ld` | Multiboot header, entry point, image layout |
| `src/kernel/gdt/` | Flat three-entry GDT: null, ring-0 code (0x08), ring-0 data (0x10) |
| `src/kernel/kernel.cpp` | `kernel_main` and subsystem bring-up order |
| `src/kernel/interrupt/` | IDT gates 0-33, exception dispatch, PIC remapping, PIT, IRQ stubs |
| `src/kernel/keyboard/` | PS/2 scan-code set 1 translation on IRQ 1 |
| `src/kernel/screen/` | VGA text mode, 80x25, 16 colours |
| `src/kernel/memory/` | 64 KB heap, bitmap of 1,024 blocks of 64 bytes |
| `src/kernel/task/` | Callback registry, 16 slots, dispatch after each shell command |
| `src/kernel/filesystem/` | Flat in-memory table: 64 files, 32-char names, 4 KB max |
| `src/kernel/security/` | Signature loader, byte-pattern scanner, quarantine, monitor callback |
| `src/kernel/shell/` | Line input, dispatch and 15 built-in commands |

### Descriptor tables

The boot path loads its own GDT before it calls `kernel_main`. The table has
three descriptors and covers the full 4 GiB flat address space:

| Index | Selector | Descriptor | Raw 64-bit value |
|---|---|---|---|
| 0 | `0x00` | null | `0x0000000000000000` |
| 1 | `0x08` | ring-0 code, base 0, limit `0xFFFFF`, 4 KiB granularity, 32-bit, readable | `0x00CF9A000000FFFF` |
| 2 | `0x10` | ring-0 data, base 0, limit `0xFFFFF`, 4 KiB granularity, 32-bit, writable | `0x00CF92000000FFFF` |

There is no TSS and there are no ring-3 descriptors, because the kernel has no
user mode. `gdt_load` writes the table with `lgdt`, reloads DS, ES, FS, GS and
SS with selector `0x10`, and reloads CS with a far return through selector
`0x08`.

The IDT populates gates 0-31 (CPU exceptions), 32 (the 100 Hz PIT) and 33 (the
keyboard). Entries 34-255 remain zero and not present. The kernel does not
claim a complete 256-gate table. Every CPU exception reaches a common frame
builder, prints a red panic screen with the vector, error code, EIP, CS,
EFLAGS and CR2 (for page faults), writes one `[PANIC]` line to COM1, and halts.

The IRQ stubs save and restore DS, ES, FS and GS but do not reload them from a
hard-coded selector. The boot path installs flat selectors and nothing changes
them afterwards, so a selector constant in the stubs would be redundant.

### Callback task model

This is a callback registry, not a scheduler. It holds up to 16 registered
callbacks. The shell calls `Task::dispatch()` after each command, and each
`READY` callback runs to completion on the kernel stack in table order. There
are no per-task stacks, no context switch, no preemption and no priority. A
callback can register or kill tasks. `security monitor start` registers the
filesystem scanner this way.

### Security scanner (precise scope)

The scanner is a byte-pattern matcher, not a security boundary.

- It scans the contents of files stored in the in-memory filesystem, in
  4,096-byte buffers.
- Signatures come from a plain-text `signatures.db` file created at boot (or
  loaded with `security load`). Each line is `Name|HexPattern|Severity`.
- It searches each file for the signature bytes and reports the first match with
  a severity (LOW, MEDIUM, HIGH, CRITICAL).
- "Quarantine" renames a file in the same in-memory table and records the match.
- "Monitor" is a registered callback that re-scans files when the shell
  dispatches it.

It provides no isolation, no privilege separation, no sandboxing, no memory
protection, no process containment and no durable audit trail. The bundled
signature set is four illustrative entries. It demonstrates pattern matching
inside a prototype kernel; it is not a malware-detection product.

## Toolchain

| Tool | Version / source |
|---|---|
| Cross compiler | `i686-elf-gcc` / `g++` 13.2.0 with binutils 2.41 |
| Toolchain bundle | `lordmilko/i686-elf-tools` release 13.2.0 |
| Assembler | NASM |
| Build system | CMake 3.10+ |
| Boot image | GRUB (`grub-mkrescue`), xorriso |
| Emulator | QEMU (`qemu-system-i386`) |
| Container | Docker with Ubuntu 22.04 |
| Host tests | GoogleTest 1.14.0 (fetched by CMake, host build only) |

All compilation, ISO generation, host tests and the QEMU smoke test run inside
the Docker image. The host needs Docker, and QEMU only for the interactive
`make run*` targets.

## Build it

```bash
git clone https://github.com/andrewaliela/citra.git
cd citra

# The Dockerfile expects the prebuilt cross-compiler archive in .toolchain/
mkdir -p .toolchain
curl -fL --retry 3 -o .toolchain/i686-elf-tools-linux.zip \
  https://github.com/lordmilko/i686-elf-tools/releases/download/13.2.0/i686-elf-tools-linux.zip

# Build the build image (one time)
make toolchain

# Configure and build. Outputs build/citra.bin and build/citra.iso
make build
```

Expected artifacts on a clean build: `build/citra.bin` is 44,040 bytes and
`build/citra.iso` is 5,111,808 bytes.

Other targets:

```bash
make configure       # re-run CMake for the cross build
make configure-host  # configure the native build for tests
make test            # build and run the 19 host unit tests
make smoke           # boot the ISO in QEMU and assert the shell marker
make format          # clang-format sources and tests
make format-check    # clang-format dry run
make lint            # clang-tidy
make clean           # remove build/ and build-host/
```

`make ci` runs format-check, lint, test, build and the QEMU smoke test.

## Run it in QEMU

GUI window (requires QEMU on the host):

```bash
qemu-system-i386 -cdrom build/citra.iso
```

Headless, capturing the kernel's COM1 serial log:

```bash
qemu-system-i386 -cdrom build/citra.iso -display none -serial stdio -monitor none -no-reboot
```

The shell renders on the VGA text console; only kernel diagnostics go to the
serial port. `make run`, `make run-headless` and `make run-debug` are
convenience wrappers for a host with QEMU.

### Recorded QEMU evidence

Verified on 2026-12-09 with the headless command above (TCG, no KVM). Real
serial output from `build/citra.iso` built from this tree:

```
[CitraOS] Kernel starting...
[CitraOS] GDT: flat 3-entry table loaded (0x08 code, 0x10 data)
[CitraOS] IDT: 34 gates installed (0-31 exceptions, 32 timer, 33 keyboard)
[CitraOS] Created default signature database
[CitraOS] Boot complete!
[CitraOS] shell ready
```

The QEMU smoke test asserts those markers and fails on a `[PANIC]` line:

```bash
make smoke
# QEMU smoke test passed: kernel reached the shell prompt
```

The exception path was checked separately with a temporary build that executed
`int3` before entering the shell. That build is not shipped. It produced:

```
[PANIC] vector=0x00000003 name=breakpoint error=0x00000000 eip=0x0010557E cs=0x00000008 eflags=0x00000246
```

The address is QEMU-specific and changes between builds.

**Hardware evidence:** none is recorded in this repository. No photo, serial
capture or boot log from physical hardware exists. The documented hardware path
is the USB write procedure below; it is untested here and should be treated as
unverified.

### Physical hardware (unverified)

```bash
# WARNING: writes to the named block device and destroys its contents
sudo dd if=build/citra.iso of=/dev/sdX bs=4M status=progress
sync
```

Then boot the target machine from that device in BIOS/legacy mode with
Multiboot support. No hardware result is claimed.

## Shell commands

There are 15 built-in commands:

| Command | Description |
|---|---|
| `help` | List commands |
| `clear` | Clear the screen |
| `echo <text>` | Print text |
| `meminfo` | Show heap statistics |
| `memtest` | Exercise allocation and free |
| `ps` | List registered callbacks |
| `kill <pid>` | Unregister a callback |
| `fsinfo` | Show filesystem statistics |
| `ls` | List files |
| `cat <file>` | Print a file |
| `touch <file>` | Create an empty file |
| `write <file> <text>` | Create a file with content |
| `rm <file>` | Remove a file |
| `security <cmd>` | Scanner commands: `status`, `load`, `scan`, `scanall`, `monitor start` or `stop`, `quarantine` |
| `reboot` | Reboot the machine |

## Test evidence

Host tests run natively (not cross-compiled) through CMake and GoogleTest and
exercise the real allocator and filesystem sources:

```bash
make test
```

Summary of the recorded run on 2026-12-09 (per-test timings omitted):

```
1/19  MemoryTest.InitReportsWholePool ........................ Passed
2/19  MemoryTest.AllocationsAreDistinctAndAligned ............ Passed
3/19  MemoryTest.RejectsOversizedRequest ..................... Passed
4/19  MemoryTest.ExhaustsPoolThenFails ....................... Passed
5/19  MemoryTest.FreeReturnsBlockToLowestFit ................. Passed
6/19  MemoryTest.FreeIgnoresNullForeignAndInteriorPointers ... Passed
7/19  MemoryTest.DoubleFreeIsIdempotent ...................... Passed
8/19  FileSystemTest.InitLeavesFilesystemEmpty ............... Passed
9/19  FileSystemTest.CreateReadAndInspectFile ................ Passed
10/19 FileSystemTest.DuplicateNameRejected ................... Passed
11/19 FileSystemTest.InvalidNamesRejected .................... Passed
12/19 FileSystemTest.OversizedFileRejected ................... Passed
13/19 FileSystemTest.ReadTruncatesToBuffer ................... Passed
14/19 FileSystemTest.ReadMissingFileFails .................... Passed
15/19 FileSystemTest.RemoveDeletesFile ....................... Passed
16/19 FileSystemTest.ListFilesReturnsEveryEntry .............. Passed
17/19 FileSystemTest.TableIsFullAtSixtyFourFiles ............. Passed
18/19 FileSystemTest.StatsTrackUsedSpace ..................... Passed
19/19 FileSystemTest.EmptyFileCanBeCreatedAndRead ............ Passed

100% tests passed, 0 tests failed out of 19
```

The tests do not cover the GDT, IDT, interrupt stubs, screen or scanner. The
QEMU smoke test covers boot and the shell marker; the GDT and IDT are exercised
by every boot.

## Known limitations

- **Callback task registry, not multitasking.** Up to 16 callbacks run to
  completion when the shell dispatches them. There are no per-task stacks, no
  context switch, no preemption, no priority and no fairness.
- **No memory protection.** No paging, no virtual memory, no user mode and no
  syscall boundary. Everything runs in ring 0.
- **Flat in-memory filesystem.** No directories, no disk driver, no
  persistence; data is lost on reboot. 64 files, 32-character names, 4 KB each.
- **64 KB heap.** 1,024 fixed 64-byte blocks; any request up to 64 bytes
  consumes one block, larger requests fail.
- **Single core.** No SMP, no APIC, no ACPI.
- **Text mode only.** VGA 80x25; no framebuffer or graphics.
- **No networking.** No NIC driver, sockets, TCP/UDP or Wi-Fi.
- **Scanner is pattern matching only.** No isolation, privilege separation,
  sandbox or real detection quality; the signature set is four examples.
- **Partial IDT.** Gates 0-33 are populated; gates 34-255 are not present.
- **No recorded hardware validation.** QEMU only.
- **Limited tests.** 19 host tests cover the allocator and filesystem; a QEMU
  smoke test covers boot to the shell. The GDT, IDT, interrupt stubs, screen
  and scanner have no unit tests.

## Roadmap

Ordered by usefulness, not promised dates:

1. Per-task stacks and a real cooperative context switch, so the registry can
   become a scheduler.
2. Paging, a user-mode address space and a syscall entry path.
3. Preemptive scheduling driven by the PIT.
4. An ATA PIO driver and a persistent on-disk filesystem.
5. Recorded hardware validation on a named, known-good machine.
6. A serial-backed shell mode so the shell can be driven headlessly.
7. A larger, documented signature format and scanner tests with fixtures.

## History and provenance

This repository is a curated public snapshot. The project's earlier private
history and working notes are retained in a private archive and are not part of
the public commit graph. See [HISTORY.md](HISTORY.md) for what the snapshot
contains and what it does not claim.

## License

MIT. See [LICENSE](LICENSE). Copyright (c) 2026 Andrew Aliela.

## Acknowledgements

GRUB and the Multiboot specification, the OSDev Wiki community, QEMU, and the
`lordmilko/i686-elf-tools` cross-compiler build.

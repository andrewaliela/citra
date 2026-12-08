![Release](https://github.com/andrewaliela/citra-os/actions/workflows/release.yml/badge.svg)

# CitraOS

A minimal, freestanding x86 (i686) kernel and interactive shell written in
C++17 and NASM assembly. It boots from a GRUB Multiboot image under QEMU or on
BIOS-capable hardware and provides a small set of kernel facilities: interrupt
handling, a bitmap heap allocator, cooperative tasks, a flat in-memory
filesystem, a signature-based file scanner and a text shell.

![CitraOS shell running in QEMU](assets/screenshot.png)

**Status: research prototype.** CitraOS is an independent systems engineering
project, not a general-purpose operating system, a security product or a
hardened platform. The limits below are real and deliberate.

**Not affiliated with the Citra emulator.** The similar name is coincidental.
This project is unrelated to the Citra Nintendo 3DS emulator or its
maintainers.

## What this is

The kernel, the Multiboot boot handoff, the heap allocator, the cooperative
scheduler, the in-memory filesystem and the shell are original work written for
this project. The build does not vendor another kernel. It stands on GRUB and
the Multiboot specification for boot, and on a standard `i686-elf` cross
compiler toolchain, NASM and CMake for the build.

It is small: **2,888 lines across 24 files in `src/`** (C++, headers, NASM and
the linker script), with no third-party runtime code in the kernel.

## Architecture

```
GRUB (Multiboot)
  └─ src/boot/boot.asm            entry, stack, call kernel_main
       └─ src/kernel/kernel.cpp   serial, screen, memory, tasks, IDT/PIC/PIT,
                                  filesystem, signature DB, shell
```

| Path | Responsibility |
|---|---|
| `src/boot/boot.asm`, `src/linker.ld` | Multiboot header, entry point, image layout |
| `src/kernel/kernel.cpp` | `kernel_main` and subsystem bring-up order |
| `src/kernel/interrupt/` | IDT gates, PIC remapping, IRQ stubs (NASM + C++) |
| `src/kernel/keyboard/` | PS/2 scan-code set 1 translation on IRQ 1 |
| `src/kernel/screen/` | VGA text mode, 80x25, 16 colours |
| `src/kernel/memory/` | 64 KB heap, bitmap of 1,024 blocks of 64 bytes |
| `src/kernel/task/` | Cooperative scheduler, 16 task slots, yield/kill |
| `src/kernel/filesystem/` | Flat in-memory table: 64 files, 32-char names, 4 KB max |
| `src/kernel/security/` | Signature loader, byte-pattern scanner, quarantine, monitor task |
| `src/kernel/shell/` | Line input, dispatch and 15 built-in commands |

### Security scanner (precise scope)

The scanner is a byte-pattern matcher, not a security boundary.

- It scans the contents of files stored in the in-memory filesystem, in
  4,096-byte buffers.
- Signatures come from a plain-text `signatures.db` file created at boot (or
  loaded with `security load`). Each line is `Name|HexPattern|Severity`.
- It searches each file for the signature bytes and reports the first match with
  a severity (LOW, MEDIUM, HIGH, CRITICAL).
- "Quarantine" renames a file in the same in-memory table and records the match.
- "Monitor" is a cooperative task that periodically re-scans files.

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

All compilation, ISO generation and test runs are meant to happen inside the
Docker image so the host needs only Docker and, for running, QEMU.

## Build it

```bash
git clone https://github.com/andrewaliela/citra-os.git
cd citra-os

# The Dockerfile expects the prebuilt cross-compiler archive in .toolchain/
mkdir -p .toolchain
curl -fL --retry 3 -o .toolchain/i686-elf-tools-linux.zip \
  https://github.com/lordmilko/i686-elf-tools/releases/download/13.2.0/i686-elf-tools-linux.zip

# Build the build image (one time)
make toolchain

# Configure and build. Outputs build/citra.bin and build/citra.iso
make build
```

Expected artifacts on a clean build: `build/citra.bin` (about 43 KB) and
`build/citra.iso` (about 5.1 MB).

Other targets:

```bash
make configure       # re-run CMake for the cross build
make configure-host  # configure the native build for tests
make test            # build and run host unit tests
make format          # clang-format sources
make format-check    # clang-format dry run
make lint            # clang-tidy
make clean           # remove build/ and build-host/
```

## Run it in QEMU

GUI window:

```bash
qemu-system-i386 -cdrom build/citra.iso
```

Headless, capturing the kernel's COM1 serial log:

```bash
qemu-system-i386 -cdrom build/citra.iso -display none -serial stdio -monitor none -no-reboot
```

The shell itself renders on the VGA text console; only kernel diagnostics go to
the serial port. `make run`, `make run-headless` and `make run-debug` are
convenience wrappers and require QEMU on the host.

### Recorded QEMU evidence

Verified on 2026-12-09 with the commands above (TCG, no KVM). Real serial
output from `build/citra.iso` built from this tree:

```
[CitraOS] Kernel starting...
[DEBUG] isr_timer address: 0x00101010
[IDT] Initializing IDT...
[IDT] IDT base address: 0x0014DA20
[IDT] IDT limit: 0x000007FF
[IDT] Installing timer handler at entry 32...
[IDT] isr_timer function address: 0x00101010
[IDT] Installing keyboard handler at entry 33...
[IDT] Setting gate 0x00000021 -> handler at 0x00101040
[IDT] Verified: offset_low=0x00001040, offset_high=0x00000010, reconstructed=0x00101040
[IDT] Setting gate 0x00000020 -> handler at 0x00101010
[IDT] Verified: offset_low=0x00001010, offset_high=0x00000010, reconstructed=0x00101010
[IDT] Loading IDT with LIDT instruction...
[IDT] Initialization complete!
[CitraOS] Created default signature database
[CitraOS] Boot complete!
```

The screenshot above is a QEMU capture of the shell after `help`, showing all 15
built-in commands.

**Hardware evidence:** none is recorded in this repository. No photo, serial
capture or boot log from physical hardware exists. The documented hardware path
is the USB write procedure below; it is untested here and should be treated as
unverified. Addresses and timing in the serial log are QEMU-specific.

### Physical hardware (unverified)

```bash
# WARNING: writes to the named block device and destroys its contents
sudo dd if=build/citra.iso of=/dev/sdX bs=4M status=progress
sync
```

Then boot the target machine from that device in BIOS/legacy mode with
Multiboot support. No hardware result is claimed.

## Shell commands

| Command | Description |
|---|---|
| `help` | List commands |
| `clear` | Clear the screen |
| `echo <text>` | Print text |
| `meminfo` | Show heap statistics |
| `memtest` | Exercise allocation and free |
| `ps` | List tasks |
| `kill <pid>` | Terminate a task |
| `fsinfo` | Show filesystem statistics |
| `ls` | List files |
| `cat <file>` | Print a file |
| `touch <file>` | Create an empty file |
| `write <file> <text>` | Create a file with content |
| `rm <file>` | Remove a file |
| `security <cmd>` | Scanner commands: `status`, `load`, `scan`, `scanall`, `monitor start|stop`, `quarantine` |
| `reboot` | Reboot the machine |

## Test evidence

Host tests run natively (not cross-compiled) through CMake and GoogleTest:

```bash
make test
```

Recorded result on 2026-12-09:

```
1/3 Test #1: SampleTest.BasicAssertion ........   Passed
2/3 Test #2: MathTests.AddWorks ...............   Passed
3/3 Test #3: UtilTests.AdddWorks ..............   Passed

100% tests passed, 0 tests failed out of 3
```

These three tests are arithmetic sanity checks. They do not exercise the
kernel, allocator, scheduler, filesystem, interrupts or scanner. There is no
kernel test suite and no automated boot test. The ISO build and the QEMU boot
above are the meaningful evidence; the unit tests only prove the test harness
works.

## Known limitations

- **Cooperative scheduling.** Tasks must call `yield()`; there is no
  preemption, priority or fairness.
- **No memory protection.** No paging, no virtual memory, no user mode and no
  syscall boundary. Everything runs in ring 0.
- **Flat in-memory filesystem.** No directories, no disk driver, no
  persistence; data is lost on reboot. 64 files, 32-character names, 4 KB each.
- **64 KB heap.** 1,024 fixed 64-byte blocks; no coalescing beyond the bitmap
  design and no large allocations.
- **Single core.** No SMP, no APIC, no ACPI.
- **Text mode only.** VGA 80x25; no framebuffer or graphics.
- **No networking.** No NIC driver, sockets, TCP/UDP or Wi-Fi.
- **Scanner is pattern matching only.** No isolation, privilege separation,
  sandbox or real detection quality; the signature set is four examples.
- **No recorded hardware validation.** QEMU only.
- **Minimal tests.** Three arithmetic unit tests; no kernel coverage.

## Roadmap

Ordered by usefulness, not promised dates:

1. A kernel test harness that runs subsystem checks in QEMU and fails on a bad
   serial transcript.
2. Paging, a user-mode address space and a syscall entry path.
3. Preemptive scheduling driven by the PIT.
4. An ATA PIO driver and a persistent on-disk filesystem.
5. Recorded hardware validation on a named, known-good machine.
6. A serial-backed shell mode so the shell can be driven headlessly.
7. A larger, documented signature format and scanner tests with fixtures.

## License

MIT. See [LICENSE](LICENSE). Copyright (c) 2026 Andrew Aliela.

## Acknowledgements

GRUB and the Multiboot specification, the OSDev Wiki community, QEMU, and the
`lordmilko/i686-elf-tools` cross-compiler build.

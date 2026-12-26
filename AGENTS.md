# AGENTS.md — citra

## Role

CitraOS: a minimal freestanding x86 (i686) kernel and interactive shell, written
in C++17 and NASM and booted from a GRUB Multiboot image under QEMU. It is a
research prototype and an independent systems-engineering project. Its operating
scope is this kernel and shell prototype; a general-purpose operating system, a
security product or a hardened platform is out of scope, and it is unrelated to
the Citra Nintendo 3DS emulator.

## Stack

`i686-elf` cross compiler, NASM, CMake and GoogleTest for host tests. The kernel
runs from the Multiboot handoff: GDT, IDT, PIC, PIT, a bitmap heap, a callback
task registry, a flat in-memory filesystem, a signature-based scanner and a text
shell. No third-party runtime code is linked into the kernel.

## Rules

- **Keep the claim honest.** The README states what this release covers and
  what is out of scope. Never describe it as an operating system for daily use, a
  hardened platform or a security product.
- **No proprietary or licensed code.** Every source file is original or a
  compatible open-source dependency, and the licence stays in place.
- **No secrets.** The repository is public. Never commit a key, token, hostname or
  private configuration.
- **Tests first for kernel behaviour.** A change to allocator, scheduling, the
  filesystem or the shell carries a host test where the logic allows, and the
  QEMU smoke test proves the image still reaches a shell.
- **Formatting and warnings are part of the build.** `make format-check` and
  `make lint` must pass before a push.

## Verification

```bash
make build     # bootable ISO
make test      # host unit tests
make lint      # clang-tidy
make smoke     # boot in QEMU and assert the shell is reached
make format-check
```

# History and provenance

## What this repository is

This is a curated public snapshot of CitraOS, an independent systems
engineering project by Andrew Aliela. It is not the project's full development
history. The earlier private working tree, notes and intermediate commits are
retained in a private archive. They are not part of this repository's commit
graph, and this file does not invent dates or events to fill the gap.

The public snapshot exists so the source, build, tests and limits can be read
and checked without exposing unrelated private workspace material.

## Public commits

| Commit / tag | Date | Contents |
|---|---|---|
| `v0.1.0` (`45cb2a2`) | 2026-12-09 | Initial public source release: kernel, build, tests and README |
| `d434073` | 2026-12-09 | README uses the canonical `citra` repository name |
| main after the 2026-12-09 honesty pass | 2026-12-09 | GDT, exception gates, honest callback task model, host tests, QEMU smoke test, CI on push and pull request, corrected README and website copy |

The dates above are the dates recorded in the public commits. They are not a
claim that the project began on that date.

## What the 2026-12-09 honesty pass changed

An external review found that several descriptions were stronger than the
code. The pass corrected the code and the copy together:

- The boot path now loads its own flat three-entry GDT and reloads every
  segment register from it. The descriptors are documented in
  `src/kernel/gdt/gdt.asm` and in the README.
- The IDT now populates CPU exception gates 0-31 in addition to the timer (32)
  and keyboard (33). Exceptions print a panic screen and halt. Gates 34-255 are
  deliberately not present, and the README says so.
- The former "cooperative scheduler" is now an honest callback registry.
  `yield()` and the misleading scheduler entry point were removed. Callbacks
  run to completion when the shell dispatches them. There are no per-task
  stacks and no context switch, and the README, website and code say that.
- The three arithmetic placeholder tests were removed. Nineteen host tests now
  exercise the real allocator and filesystem sources.
- A QEMU smoke test boots the ISO, captures COM1 and asserts that the kernel
  reaches the shell. CI runs it, the host tests and the ISO build on every push
  and pull request.
- The README clone directory, command count, artifact sizes, known limitations
  and test evidence were corrected. Template comments and `[DEBUG]` serial
  noise were removed.

## Release status

`v0.1.0` is the initial public source release. Its tag is left at the original
commit. The source on `main` is newer than that tag. The v0.1.0 ISO asset was
built before the honesty pass and does not contain the GDT, exception, task
model, test or CI changes described above. A new tagged release should be cut
from `main` when the owner is ready; this file will then record that tag.

## What is not claimed

- No physical hardware validation is recorded. QEMU is the only environment
  used for the recorded boot evidence.
- No security guarantee is claimed. The signature scanner is a byte-pattern
  matcher inside a prototype kernel.
- No production readiness, uptime, support commitment or customer usage is
  claimed.
- No complete 256-gate IDT is claimed. Only gates 0-33 are populated.

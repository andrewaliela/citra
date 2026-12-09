#pragma once

#include <stdint.h>

// Selectors for the flat GDT installed by src/kernel/gdt/gdt.asm.
// The descriptor bytes and their meaning are documented in that file.
namespace GDT {

constexpr uint16_t NULL_SELECTOR = 0x00;
constexpr uint16_t KERNEL_CODE_SELECTOR = 0x08;
constexpr uint16_t KERNEL_DATA_SELECTOR = 0x10;

} // namespace GDT

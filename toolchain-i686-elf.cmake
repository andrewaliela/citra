# toolchain-i686-elf.cmake

set(CMAKE_SYSTEM_NAME Generic)
set(CMAKE_SYSTEM_PROCESSOR i686)

# Prefix for your cross-compiler
set(CROSS /usr/local/bin/i686-elf)

# Compilers
set(CMAKE_C_COMPILER ${CROSS}-gcc)
set(CMAKE_CXX_COMPILER ${CROSS}-g++)
set(CMAKE_ASM_NASM_COMPILER nasm)

# Tell CMake we do NOT have a system root
set(CMAKE_SYSROOT "")

# Prevent CMake from testing compiler by running the produced binary
set(CMAKE_TRY_COMPILE_TARGET_TYPE STATIC_LIBRARY)

# ASM dialect
set(CMAKE_ASM_NASM_OBJECT_FORMAT elf32)

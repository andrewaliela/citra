cmake_minimum_required(VERSION 3.10)
project(TinyOS_Simulator LANGUAGES C CXX)

# -------------------------
# Basic project settings
# -------------------------
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
set(TIDY_HEADER_FILTER "^(src|include)")

# -------------------------
# Coverage option (host only)
# -------------------------
option(ENABLE_COVERAGE "Enable coverage reporting" ON)
if(ENABLE_COVERAGE)
    message(STATUS "Coverage option enabled (host builds only)")
    add_compile_options(--coverage)
    add_link_options(--coverage)
endif()

# -------------------------
# Toolchain / cross-compiling info
# -------------------------
if(CMAKE_CROSSCOMPILING)
    message(STATUS "CMake: cross-compiling mode detected (CMAKE_CROSSCOMPILING=ON)")
else()
    message(STATUS "CMake: native build (CMAKE_CROSSCOMPILING=OFF)")
endif()

# -------------------------
# Find required tools
# -------------------------
find_program(NASM_EXECUTABLE nasm)
if(NOT NASM_EXECUTABLE)
    message(WARNING "nasm not found in PATH. Assembling may fail.")
else()
    message(STATUS "Found NASM: ${NASM_EXECUTABLE}")
endif()

find_program(GRUB_MKRESCUE grub-mkrescue)
if(NOT GRUB_MKRESCUE)
    message(WARNING "grub-mkrescue not found in PATH; ISO creation may fail.")
endif()

# -------------------------
# Source files
# -------------------------
set(ASM_SOURCES
    boot/boot.asm
    kernel/gdt/gdt.asm
    kernel/interrupt/isr.asm
    kernel/interrupt/isr_exceptions.asm
    kernel/interrupt/isr_keyboard.asm
)

set(CXX_SOURCES
    kernel/filesystem/filesystem.cpp
    kernel/interrupt/exception.cpp
    kernel/interrupt/idt.cpp
    kernel/interrupt/irq.cpp
    kernel/keyboard/keyboard.cpp
    kernel/memory/memory.cpp
    kernel/screen/screen.cpp
    kernel/security/security.cpp
    kernel/shell/shell.cpp
    kernel/task/task.cpp
    kernel/kernel.cpp
)

# -------------------------
# Toolchain flags
# -------------------------
if(NOT DEFINED KERNEL_ASFLAGS)
    set(KERNEL_ASFLAGS -f elf32)
endif()
if(NOT DEFINED KERNEL_CFLAGS)
    set(KERNEL_CFLAGS -ffreestanding -O2 -Wall -Wextra -fno-exceptions -fno-rtti -m32)
endif()

message(STATUS "Assembler flags: ${KERNEL_ASFLAGS}")
message(STATUS "C/C++ flags: ${KERNEL_CFLAGS}")

# -------------------------
# Build ASM objects
# -------------------------
set(ASM_OBJECTS "")
foreach(asm_file ${ASM_SOURCES})
    get_filename_component(basename ${asm_file} NAME_WE)
    set(obj_file ${CMAKE_BINARY_DIR}/${basename}.o)

    add_custom_command(
        OUTPUT ${obj_file}
        COMMAND ${NASM_EXECUTABLE} ${KERNEL_ASFLAGS} ${CMAKE_SOURCE_DIR}/src/${asm_file} -o ${obj_file}
        DEPENDS ${CMAKE_SOURCE_DIR}/src/${asm_file}
        COMMENT "Assembling ${asm_file}"
    )
    list(APPEND ASM_OBJECTS ${obj_file})
endforeach()

# -------------------------
# Build C++ objects
# -------------------------
set(CXX_OBJECTS "")
foreach(cpp_file ${CXX_SOURCES})
    get_filename_component(basename ${cpp_file} NAME_WE)
    set(obj_file ${CMAKE_BINARY_DIR}/${basename}.o)

    add_custom_command(
        OUTPUT ${obj_file}
        COMMAND ${CMAKE_CXX_COMPILER} ${KERNEL_CFLAGS} -c ${CMAKE_SOURCE_DIR}/src/${cpp_file} -o ${obj_file}
        DEPENDS ${CMAKE_SOURCE_DIR}/src/${cpp_file}
        COMMENT "Compiling ${cpp_file}"
    )
    list(APPEND CXX_OBJECTS ${obj_file})
endforeach()

# -------------------------
# Link kernel
# -------------------------
set(KERNEL_BIN ${CMAKE_BINARY_DIR}/citra.bin)
add_custom_command(
    OUTPUT ${KERNEL_BIN}
    COMMAND ${CMAKE_COMMAND} -E make_directory ${CMAKE_BINARY_DIR}
    COMMAND ${CMAKE_CXX_COMPILER} -m32 -ffreestanding -nostdlib
            -Wl,-T,${CMAKE_SOURCE_DIR}/src/linker.ld
            -o ${KERNEL_BIN} ${ASM_OBJECTS} ${CXX_OBJECTS}
    DEPENDS ${ASM_OBJECTS} ${CXX_OBJECTS}
    COMMENT "Linking kernel -> ${KERNEL_BIN}"
)
add_custom_target(kernel ALL DEPENDS ${KERNEL_BIN})

# -------------------------
# Bootable ISO
# -------------------------
set(ISO_BIN ${CMAKE_BINARY_DIR}/citra.iso)
add_custom_command(
    OUTPUT ${ISO_BIN}
    COMMAND ${CMAKE_COMMAND} -E make_directory ${CMAKE_BINARY_DIR}/iso/boot/grub
    COMMAND ${CMAKE_COMMAND} -E copy ${KERNEL_BIN} ${CMAKE_BINARY_DIR}/iso/boot/
    COMMAND ${CMAKE_COMMAND} -E echo "set timeout=0" > ${CMAKE_BINARY_DIR}/iso/boot/grub/grub.cfg
    COMMAND ${CMAKE_COMMAND} -E echo "set default=0" >> ${CMAKE_BINARY_DIR}/iso/boot/grub/grub.cfg
    COMMAND ${CMAKE_COMMAND} -E echo "" >> ${CMAKE_BINARY_DIR}/iso/boot/grub/grub.cfg
    COMMAND ${CMAKE_COMMAND} -E echo "menuentry \"CitraOS\" {" >> ${CMAKE_BINARY_DIR}/iso/boot/grub/grub.cfg
    COMMAND ${CMAKE_COMMAND} -E echo "    multiboot /boot/citra.bin" >> ${CMAKE_BINARY_DIR}/iso/boot/grub/grub.cfg
    COMMAND ${CMAKE_COMMAND} -E echo "    boot" >> ${CMAKE_BINARY_DIR}/iso/boot/grub/grub.cfg
    COMMAND ${CMAKE_COMMAND} -E echo "}" >> ${CMAKE_BINARY_DIR}/iso/boot/grub/grub.cfg
    COMMAND ${GRUB_MKRESCUE} -o ${ISO_BIN} ${CMAKE_BINARY_DIR}/iso
    DEPENDS ${KERNEL_BIN}
    COMMENT "Creating bootable ISO ${ISO_BIN}"
)
add_custom_target(iso ALL DEPENDS ${ISO_BIN})

# -------------------------
# QEMU run targets
# -------------------------
add_custom_target(run
    COMMAND qemu-system-i386 -cdrom ${ISO_BIN}
    DEPENDS iso
    COMMENT "Run CitraOS (GUI) with QEMU"
)
add_custom_target(run-non-gui
    COMMAND qemu-system-i386 -cdrom ${ISO_BIN} -nographic -serial mon:stdio
    DEPENDS iso
    COMMENT "Run CitraOS (headless) with QEMU"
)

# -------------------------
# Unit tests (host only)
# -------------------------
if(NOT CMAKE_CROSSCOMPILING)
    message(STATUS "Configuring host unit tests (GoogleTest)")
    enable_testing()

    include(FetchContent)
    FetchContent_Declare(
        googletest
        URL https://github.com/google/googletest/archive/refs/tags/v1.14.0.zip
    )
    FetchContent_MakeAvailable(googletest)

    add_executable(tests
        tests/test_memory.cpp
        tests/test_filesystem.cpp
        tests/test_task.cpp
        tests/test_security_scan.cpp
        src/kernel/memory/memory.cpp
        src/kernel/filesystem/filesystem.cpp
        src/kernel/task/task.cpp
    )
    target_include_directories(tests PRIVATE ${CMAKE_SOURCE_DIR}/src/kernel)
    target_include_directories(tests PRIVATE ${CMAKE_SOURCE_DIR}/src/kernel/security)
    target_link_libraries(tests PRIVATE GTest::gtest_main)
    include(GoogleTest)
    gtest_discover_tests(tests)

    add_custom_target(coverage
        COMMAND ${CMAKE_SOURCE_DIR}/scripts/gen_coverage.sh
        WORKING_DIRECTORY ${CMAKE_SOURCE_DIR}
        COMMENT "Running tests and generating coverage"
    )
else()
    message(STATUS "Cross-compiling: skipping host unit tests and googletest fetch.")
endif()

# -------------------------
# clang-format / clang-tidy
# -------------------------
file(GLOB_RECURSE ALL_CXX_SOURCE_FILES
    ${CMAKE_SOURCE_DIR}/src/**/*.cpp
    ${CMAKE_SOURCE_DIR}/src/**/*.h
    ${CMAKE_SOURCE_DIR}/tests/**/*.cpp
)

add_custom_target(format
    COMMAND clang-format -i ${ALL_CXX_SOURCE_FILES}
    COMMENT "Running clang-format on all sources"
)

add_custom_target(tidy
    COMMAND clang-tidy ${ALL_CXX_SOURCE_FILES}
        --header-filter=${TIDY_HEADER_FILTER}
        -p ${CMAKE_BINARY_DIR}
        --system-headers=false
        --quiet
    COMMENT "Run clang-tidy on sources"
)

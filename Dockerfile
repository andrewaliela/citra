FROM ubuntu:22.04

ENV DEBIAN_FRONTEND=noninteractive

# Install base build tools, cross-compilation deps, and quality tools
RUN apt-get update && apt-get install -y \
    build-essential \
    cmake \
    nasm \
    xorriso \
    grub-pc-bin \
    grub-common \
    clang-format \
    clang-tidy \
    gcovr \
    curl \
    wget \
    git \
    pkg-config \
    g++ \
    python3 \
    unzip \
    qemu-system-x86 \
    && rm -rf /var/lib/apt/lists/*

# Install prebuilt i686-elf cross-compiler toolchain
# GCC 13.2.0 + Binutils 2.41 from lordmilko/i686-elf-tools
# The zip is downloaded on the host and copied into the build context
COPY .toolchain/i686-elf-tools-linux.zip /tmp/i686-elf-tools.zip
RUN mkdir -p /tmp/i686-elf \
    && unzip /tmp/i686-elf-tools.zip -d /tmp/i686-elf \
    && cp -a /tmp/i686-elf/bin/* /usr/local/bin/ \
    && mkdir -p /usr/local/lib/gcc /usr/local/libexec/gcc /usr/local/i686-elf \
    && cp -a /tmp/i686-elf/lib/gcc/* /usr/local/lib/gcc/ \
    && cp -a /tmp/i686-elf/libexec/gcc/* /usr/local/libexec/gcc/ \
    && cp -a /tmp/i686-elf/i686-elf/* /usr/local/i686-elf/ \
    && rm -rf /tmp/i686-elf-tools.zip /tmp/i686-elf

# Verify toolchain
RUN i686-elf-gcc --version && i686-elf-g++ --version && nasm --version

WORKDIR /workspace

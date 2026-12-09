.PHONY: help build test configure configure-host format format-check lint clean run run-headless run-debug ci smoke toolchain docker-shell

# ---------------------------------------------------------------
# CitraOS Makefile - Dockerized build/test/ISO pipeline
# Never run host-mutating USB writes or push without authorization.
# ---------------------------------------------------------------

help: ## Show this help
	@echo "CitraOS Makefile"
	@echo ""
	@echo "Build targets (run inside Docker):"
	@echo "  make configure      Configure CMake (cross-compile for ISO)"
	@echo "  make build          Build bootable ISO image"
	@echo "  make configure-host Configure CMake (host native for tests)"
	@echo "  make test           Run host unit tests (GoogleTest)"
	@echo "  make smoke          Boot the ISO in QEMU and assert the shell is reached"
	@echo "  make ci             Run all quality gates (format-check, lint, test, build, smoke)"
	@echo ""
	@echo "Quality targets (run inside Docker):"
	@echo "  make format         Format source code (clang-format)"
	@echo "  make format-check   Check formatting (dry-run)"
	@echo "  make lint           Run static analysis (clang-tidy)"
	@echo "  make clean          Remove build artifacts"
	@echo ""
	@echo "Host-only targets (require QEMU on host):"
	@echo "  make run            Run ISO in QEMU (GUI)"
	@echo "  make run-headless   Run ISO in QEMU (headless, serial)"
	@echo "  make run-debug      Run ISO in QEMU (debug: interrupt + cpu_reset traces)"
	@echo ""
	@echo "Docker targets:"
	@echo "  make toolchain      Build Docker image with cross-compiler toolchain"
	@echo "  make docker-shell   Open shell in the Docker container"

toolchain: ## Build Docker image with i686-elf cross-compiler
	docker compose build

docker-shell: ## Open interactive shell in build container
	docker compose run --rm app bash

configure: ## Configure CMake for cross-compilation (ISO)
	docker compose run --rm app sh -c 'rm -rf build && cmake -S . -B build -DCMAKE_TOOLCHAIN_FILE=toolchain-i686-elf.cmake'

build: configure ## Build bootable ISO image
	docker compose run --rm app make -C build

configure-host: ## Configure CMake for host-native build (tests)
	docker compose run --rm app sh -c 'rm -rf build-host && cmake -S . -B build-host'

test: configure-host ## Run host unit tests (GoogleTest)
	docker compose run --rm app sh -c 'make -C build-host && cd build-host && ctest --output-on-failure'

format: ## Format all source files (clang-format)
	docker compose run --rm app sh -c 'find src tests \( -name "*.cpp" -o -name "*.h" \) | xargs clang-format -i'

format-check: ## Check formatting without modifying files
	docker compose run --rm app sh -c 'find src tests \( -name "*.cpp" -o -name "*.h" \) | xargs clang-format --dry-run --Werror'

lint: configure-host ## Run static analysis (clang-tidy)
	docker compose run --rm app sh -c 'find src -name "*.cpp" -o -name "*.h" | xargs clang-tidy -p build-host --quiet'

clean: ## Remove build directories
	docker compose run --rm app rm -rf build build-host

smoke: build ## Boot the ISO in QEMU and assert the shell is reached
	docker compose run --rm app sh scripts/qemu-smoke.sh build/citra.iso

run: ## Run ISO in QEMU (GUI, host only)
	qemu-system-i386 -cdrom build/citra.iso

run-headless: ## Run ISO in QEMU (headless, host only)
	qemu-system-i386 -cdrom build/citra.iso -nographic -serial mon:stdio

run-debug: ## Run ISO in QEMU (debug traces: interrupts + cpu resets, host only)
	qemu-system-i386 -cdrom build/citra.iso -serial stdio -no-reboot -d int,cpu_reset

ci: format-check lint test build ## Run all CI quality gates
	docker compose run --rm app sh scripts/qemu-smoke.sh build/citra.iso
	@echo "All CI checks passed"

# Haiku Operating System Development Environment

This directory contains the source code for the Haiku operating system and its associated build tools. Haiku is an open-source operating system inspired by BeOS, designed for personal computing with a focus on speed, user-friendliness, and a unified desktop experience.

## Project Overview

*   **Purpose:** To provide a fast, simple to use, easy to learn, and powerful open-source operating system for personal computing.
*   **Inspiration:** BeOS
*   **Key Technologies:**
    *   **Core Language:** Primarily C++
    *   **Build System:** Jam
    *   **Version Control:** Git
*   **Goals:**
    *   Sensible defaults with minimal configuration.
    *   Clean, clear, concise code.
    *   Unified desktop environment.

## Building and Running

Haiku can be built on Haiku itself, Linux, FreeBSD, and macOS.

### Prerequisites

**Required Software:**
*   `jam` (Jam 2.5-haiku-20111222)
*   Haiku's cross-compiler
*   `git`
*   `gcc`/`g++` and binutils (`as`, `ld`, etc.)
*   (GNU) `make`
*   `bison` (2.4 or better)
*   `flex` and `lex`
*   `makeinfo` (part of `texinfo`, for GCC 4)
*   `autoheader` (part of `autoconf`, for GCC)
*   `automake` (for GCC)
*   `awk`
*   `nasm`
*   `wget`
*   `[un]zip`
*   `xorriso`
*   `mtools`
*   `python3`
*   Case-sensitive file system

**Required Libraries:**
*   `zlib`
*   `zstd`

**Haiku for ARM (additional):**
*   `mkimage`

### Source Acquisition

```bash
git clone https://review.haiku-os.org/haiku.git
git clone https://review.haiku-os.org/buildtools.git
```

### Building Jam (for non-Haiku platforms)

```bash
cd buildtools/jam
make
sudo ./jam0 install
# Or, to install locally:
# ./jam0 -sBINDIR=$HOME/bin install
```

### Configuring the Build

The `configure` script generates `BuildConfig` in `generated/build`. It needs to be run when `configure` or cross-compilation tools are updated.

**Example: Configure an x86_64 (GCC 8) build**
```bash
cd haiku/generated.x86_64
../configure --cross-tools-source ../../buildtools --build-cross-tools x86_64
```

**Example: Configure a 32-bit GCC 2.95/GCC 8 Hybrid (from non-Haiku)**
```bash
cd haiku/generated.x86gcc2
../configure \
	--cross-tools-source ../../buildtools/ \
	--build-cross-tools x86_gcc2 \
	--build-cross-tools x86
```

**Example: Configure a 32-bit GCC 2.95/GCC 8 Hybrid (from Haiku)**
```bash
cd haiku/generated.x86gcc2
../configure --target-arch x86_gcc2 --target-arch x86
```

For more options, run `./configure --help`.

### Building Haiku via Jam

You can run `jam` from the top-level Haiku directory, from within a `generated.*` folder, or from a specific component's directory.

**Building a Haiku anyboot image (Nightly)**
```bash
jam -q @nightly-anyboot
```
(Generates `haiku-nightly-anyboot.iso`)

**Building a Haiku raw image (Nightly)**
```bash
jam -q @nightly-raw
```
(Generates `haiku.image`)

**Building a VMware image file**
```bash
jam -q @nightly-vmware
```
(Generates `haiku.vmdk`)

**Directory Installation (Haiku only)**
```bash
HAIKU_INSTALL_DIR=/Haiku jam -q @install
```

**Building individual components**
```bash
jam -q Debugger
# Or from the component's directory:
# cd src/apps/debugger && jam -q
# Force rebuild:
# jam -qa Debugger
```

### Bootstrap Build

For new architectures or when compiling *build packages*.

**Setup:**
1.  Ensure you have `haiku`, `buildtools`, `haikuporter`, `haikuports.cross`, `haikuports` repositories.
2.  Create a clean build directory: `mkdir generated.myarch && cd generated.myarch`
3.  Configure:
    ```bash
    ../configure -j4 \
      --build-cross-tools myarch --cross-tools-source ../../buildtools \
      --bootstrap ../../haikuporter/haikuporter ../../haikuports.cross ../../haikuports
    ```

**Build:**
```bash
jam -q @bootstrap-raw
```

### Running Haiku

**On Real Hardware:**
Use the `BootManager` configurator:
```bash
BootManager
```

**On Emulated Hardware:**
Build a disk image (e.g., `haiku.image`) and provide its path to your emulator (e.g., QEMU).

## Development Conventions

*   **Coding Guidelines:** Refer to the [patch submitting guidelines](https://dev.haiku-os.org/wiki/CodingGuidelines/SubmittingPatches).
*   **Documentation:** Contribute to the API documentation located in `docs/user`.
*   **Translations:** Information available on [wiki:i18n](https://dev.haiku-os.org/wiki/i18n).
*   **Software Ports:** Managed via [HaikuPorts](https://github.com/haikuports/haikuports/).
*   **Infrastructure:** Contributions to infrastructure are managed on [GitHub](https://github.com/haiku/infrastructure/).
*   **File System:** Development requires a case-sensitive file system.

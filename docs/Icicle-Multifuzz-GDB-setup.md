# Setting Up Icicle and MultiFuzz on Apple Silicon

## Overview

In this guide, I’ll walk you through how I set up Icicle and MultiFuzz on my Apple Silicon (M1/M2) Mac. I’ll cover all the steps I took, from installation to troubleshooting, including the challenges I faced and how I solved them. Hopefully, this will help others who are trying to do the same thing!

## Prerequisites

Before diving in, I made sure I had the following installed:

- **Homebrew** (for package management)
- **Xcode Command Line Tools** (for development tools)
- **Rust and Cargo** (for building MultiFuzz)

### Step 1: Install Required Tools

#### 1.1 Install Homebrew
First, I installed Homebrew to manage the various packages I needed.

```bash
/bin/bash -c "$(curl -fsSL https://raw.githubusercontent.com/Homebrew/install/HEAD/install.sh)"
```

#### 1.2 Install Xcode Command Line Tools
Next, I installed the Xcode Command Line Tools. This provided me with the necessary compilers and debuggers.

```bash
xcode-select --install
```

#### 1.3 Install Rust and Cargo
Since MultiFuzz is written in Rust, I installed Rust and Cargo as well.

```bash
curl --proto '=https' --tlsv1.2 -sSf https://sh.rustup.rs | sh
source $HOME/.cargo/env
```

### Step 2: Clone MultiFuzz Repository

Once I had the tools ready, I cloned the MultiFuzz repository from GitHub.

```bash
git clone https://github.com/MultiFuzz/MultiFuzz.git
cd MultiFuzz
```

### Step 3: Initialize Ghidra Submodule

After that, I initialized the Ghidra submodule required by MultiFuzz.

```bash
git submodule update --init ghidra
```

### Step 4: Build MultiFuzz

With everything in place, I navigated to the MultiFuzz directory and built the project.

```bash
cargo build --release
```

### Step 5: Prepare the Target Firmware

I created a directory inside the MultiFuzz folder to hold my firmware file and then moved the firmware binary into this new directory.

```bash
mkdir firmware
cp /path/to/your/firmware/PLC.elf ./firmware/
```

### Step 6: Run MultiFuzz

Next, I ran the fuzzer on my target firmware. This step generated a `config.yml` file, which I later needed to tweak.

```bash
cargo run --release -- ./firmware
```

### Step 7: Integrate Icicle Emulator

To integrate the Icicle emulator with MultiFuzz, I edited the `config.yml` file that was generated in the previous step.

Here’s what I added:

```yaml
emulator:
  type: icicle
  path: /path/to/icicle  # Replace with the actual path to your Icicle binary
  args:
    - -arg1  # Add any necessary arguments for Icicle
    - -arg2
```

### Step 8: Troubleshooting GDB Compatibility Issues

#### Problem: GDB isn’t natively supported on Apple Silicon.
**Solution:** At first, I tried to use GDB for debugging, but I quickly ran into issues because GDB doesn’t natively support Apple Silicon. To get around this, I switched to **LLDB**, which works perfectly on Apple Silicon.

#### Problem: Issues with codesigning GDB on macOS.
**Solution:** I found that codesigning GDB was really tricky and prone to errors. So instead of struggling with that, I moved to LLDB, which doesn’t need codesigning and integrates well with macOS.

### Step 9: Use LLDB for Debugging

Since LLDB is fully supported on Apple Silicon, I used it instead of GDB for debugging.

#### 9.1 Start LLDB

I started LLDB and attached it to the firmware binary directly.

```bash
lldb ./firmware/PLC.elf
```

#### 9.2 Connect LLDB to Icicle (if needed)

If Icicle supports remote debugging, I used the following commands to connect LLDB to Icicle:

```bash
lldb
(lldb) target create ./firmware/PLC.elf
(lldb) process connect connect://localhost:1234
```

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
cp /Users/devangshetty/Desktop/Uni/2024-sem2/MWS/PLC.elf ./firmware/
```

### Step 6: Run MultiFuzz

Next, I ran the fuzzer on my target firmware. This step generated a `config.yml` file, which I later needed to tweak.

```bash
cargo run --release -- ./firmware
```


### Step 7: Troubleshooting GDB Compatibility Issues

#### Problem: GDB isn’t natively supported on Apple Silicon.
**Solution:** I encountered significant issues with GDB on Apple Silicon since it’s not natively supported. Instead of struggling with this, I downloaded the GNU Arm Embedded Toolchain, which includes `arm-none-eabi-gdb`. I extracted the tarball and used the GDB binary directly from the extracted `bin` directory, which worked well even on Apple Silicon.

**How We Did It:**  
- I downloaded the tarball for the GNU Arm Embedded Toolchain from ARM's website.
- After extracting it, I navigated to the `bin` directory where the `arm-none-eabi-gdb` binary was located.
- I ran `arm-none-eabi-gdb` directly from this directory, bypassing the system's PATH, which was trying to use the incompatible version.

```bash
./arm-none-eabi-gdb -ex 'target remote :1234' /Users/devangshetty/MultiFuzz/firmware/Firmata.elf
```

**GDB should look like this:**
<img width="1110" alt="Screenshot 2024-08-18 at 8 40 14 PM" src="https://github.cs.adelaide.edu.au/Mobile-And-Wireless-Systems-2024/FuzzTrapGamma/assets/4048/5a209608-7618-4a62-8808-293e9add418c">


This approach allowed me to debug the firmware with MultiFuzz, even though the GDB was technically not fully compatible with Apple Silicon.

~~### Step 8: Use LLDB for Debugging~~

~~Since LLDB is fully supported on Apple Silicon, I used it instead of GDB for debugging.~~

~~#### 8.1 Start LLDB~~

~~I started LLDB and attached it to the firmware binary directly.~~

~~```bash~~
~~lldb ./firmware/PLC.elf~~
~~```~~

~~#### 8.2 Connect LLDB to Icicle (if needed)~~

~~If Icicle supports remote debugging, I used the following commands to connect LLDB to Icicle:~~

~~```bash~~
~~lldb~~
~~(lldb) target create ./firmware/PLC.elf~~
~~(lldb) process connect connect://localhost:1234~~
~~```~~

### Step 8: Fuzzing with MultiFuzz and Analyzing Crashes

Once everything was set up, I started fuzzing my firmware with MultiFuzz. The fuzzer began testing various inputs, and I could see the errors and crashes being logged in the `crashes` folder.
<img width="1203" alt="Screenshot 2024-08-16 at 5 27 26 PM" src="https://github.cs.adelaide.edu.au/Mobile-And-Wireless-Systems-2024/FuzzTrapGamma/assets/4048/19649ff6-3cc1-47fb-8da8-54a5d7dbb36f">



The crashes folder contains detailed information about each crash, including the input that caused it and a call stack.
<img width="721" alt="Screenshot 2024-08-16 at 5 30 35 PM" src="https://github.cs.adelaide.edu.au/Mobile-And-Wireless-Systems-2024/FuzzTrapGamma/assets/4048/4b5b7600-3b22-44db-bd62-45ed924f256c">


**Code Snippet to Replay Crashes:**

```bash
REPLAY=/Users/devangshetty/MultiFuzz/workdir/crashes/0x800876b_0x800876a_jump_null cargo run --release -- /Users/devangshetty/MultiFuzz/firmware
```

This command allows you to replay the specific crash and gather more details.

#### How to Analyze Crashes:
- The crashes are stored in the `/Users/devangshetty/MultiFuzz/workdir/crashes` folder.
- Each entry in the crashes folder is an input that triggered a crash.
- You can replay a crash to get more details, including the call stack and the last few executed blocks.

By replaying the crashes and analyzing the logs, I was able to identify and understand the bugs in the firmware. This process was crucial for improving the firmware’s robustness and security.

### Step 9: Setting Up Ghidra for Analysis

**Ghidra Installation:**
- I downloaded Ghidra from the official website and unzipped it to a directory.
- Launched Ghidra and created a new project.
- Imported the firmware file (`Firtmata.elf`) into Ghidra for analysis.

**Analyzing the Firmware:**
- I used Ghidra’s disassembly and decompiler tools to inspect the code, particularly focusing on the interrupt handlers.
- Specific attention was given to the `HAL_TIM_IRQHandler` function which caused segmentation faults during fuzzing.

<img width="895" alt="Screenshot 2024-08-23 at 6 00 48 PM" src="https://github.cs.adelaide.edu.au/Mobile-And-Wireless-Systems-2024/FuzzTrapGamma/assets/4048/7dc9ce3a-48e7-437a-be01-aee7de70d834">

<img width="469" alt="Screenshot 2024-08-23 at 6 00 59 PM" src="https://github.cs.adelaide.edu.au/Mobile-And-Wireless-Systems-2024/FuzzTrapGamma/assets/4048/1fb35a6c-49b0-4e8a-bb3a-287c87e39180">


**Auto Analysis Configuration:**
- Configured the auto-analysis options to ensure all relevant processors and memory regions were included.

<img width="1000" alt="Screenshot 2024-08-23 at 6 15 50 PM" src="https://github.cs.adelaide.edu.au/Mobile-And-Wireless-Systems-2024/FuzzTrapGamma/assets/4048/edebbaf9-ea4d-4874-a844-827e8069c793">


**Troubleshooting with Ghidra:**
- The errors in the firmware were analyzed by comparing the disassembled instructions with the source code and understanding the flow of execution.
- The segmentation fault in `HAL_TIM_IRQHandler` was traced back to potential issues in how memory was accessed during the interrupt handling.



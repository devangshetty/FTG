# FuzzTrapGamma

Repository for Fuzztrap project as part of Mobile and Wireless Computing 2024

## Getting Started with Zephyr Projects

### Get Zephyr and the tools
Follow this getting started guide to get Zephyr, tools and SDK installed:
[Zephyr Getting Started](https://docs.zephyrproject.org/latest/develop/getting_started/index.html)

This will take a long time to install everything

NOTE: It must be placed at a path with no spaces in it. The recommended location is the home directory

### Clone this repository

Clone the repository to a convenient path. Ensure the path has no spaces in it. The easiest location
is to clone it into the `zephyrproject` directory that was created in the previous step, but this is
not necessary.

### Build the project

`cd` into the `stm32app` directory and then execute:
```sh
west build  -b stm32l476g_disco -p auto
```

Note: currently there are numerous compile errors. This will be fixed shortly

The monolithic `.elf` file will be in the created `build` directory

### Flash the board

Ensure the board is connected the computer, then execute

```
west flash
```

to flash the firmware onto the board

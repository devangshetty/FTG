# Firmware Files for deliberate bug

This is a simple project to introduce a deliberate bug, to experiment with gdb
and help triage further bugs

## Building

### Prerequistes
* `arm-gcc-eabi-none` The arm compiler
* `cmake` The build system builder
* `ninja` Actually builds the project


Generate the build files

```
cmake -B build -G ninja
```

Change to the build directory and build

```
cd build
ninja
```


# STM32 Board Project

This is the project for the STM32 board component of Fuzztrap.

## Building

### Install Zephyr
Ensure the Zephyr project and SDK are installed as per the [Getting Started](https://docs.zephyrproject.org/latest/develop/getting_started/index.html) guide. The best place to install Zephyr is in your Home directory, but any location is possible as long as there are no spaces in the path.

### Build this project

These Instructions assume you are using a Linux or macOS based system. It has not been tested on a Windows based computer. In the case of Windows, some adjustments may be required.

Ensure this current directory is the stm32app directory

```
$ pwd
/..../FuzzTrapGamma/stm32app/
```

Source the Zephyr setup file to set the appropriate environment variables

```
source <zephyr-project-install-path>/zephyr/zephyr-env.sh
```

Reactivate the Python Virtual Environment (from the setup)

```
source <zephyr-project-install-path>/.venv/bin/activate
```

Now execute the build command to compile a pristine version of the project

```
west build -p always -b stm32l476g_disco
```

### Flashing the board

Connect the board to the computer via the micro-usb port (i.e. through the ST-Link embedded on the board), then execute

```
west flash
```

This should program the board and reset it to start executing the new program

### Watching the debug output

The `screen` program can be used to monitor the debug UART passed through the ST-Link

```
screen screen -L /dev/tty.usbmodem142303 115200
```

where `/dev/tty.usbmodem142303` is the serial device for the ST-Link. Note that this is likely to be slightly different each time the device is enumerated (plugged and unplugged) and between operating systems. On macOS is is of the form `/dev/tty.usbmodem<random numbers>`. Look in the `/dev/` directory to find the correct device.

You may need to press the black button to restart the board to capture the initial output.

When finished with the session press `ctrl` + `a` + `k`.


## Hardware Connections

This project uses the STM32L476g Discovery Board

### PIR sensor

Connect:
* '+' to 3V3
* '-' to GND
* D to PH0

### VL53l1X Laser ToF Distance Sensor

Connect:
* '+' to 3V
* '-' to GND
* SDA to PB7
* SCL to PB6
* GPIO1 to PE8
* XSHUT to PD0

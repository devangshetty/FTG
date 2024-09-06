# ESP32 Component

This part of the project contains the project for the ESP32 board,
which is a derivative of the DevKit C.

Currently it takes a image using the in-built camera every minute and stores
the image to an internal partition of the FLASH storage. It also activates the
WiFi in Access Point mode to allow clients to connect to it.

For the functionality of the co-processor to be complete, the SPI bridge needs
to be implemented using [SPI Slave](https://docs.espressif.com/projects/esp-idf/en/stable/esp32/api-reference/peripherals/spi_slave.html), to accept commands to
trigger the camera and WiFi. A [Webserver](https://docs.espressif.com/projects/esp-idf/en/stable/esp32/api-reference/protocols/esp_http_server.html) also needs
to be implemented to allow control of the device and access to the images.

## Dependencies

This project uses the ESP-IDF. Follow the [Getting Started Guide](https://docs.espressif.com/projects/esp-idf/en/stable/esp32/get-started/linux-macos-setup.html)
for information on which dependencies to install. For macOS:

```
brew install cmake ninja dfu-util
```

## ESP-IDF

Create a directory in your home directory to store the IDF, then clone the IDF
from GitHub

```
mkdir -p ~/esp
cd ~/esp
git clone -b v5.3.1 --recursive https://github.com/espressif/esp-idf.git
```

Then run the installer to download all the additional components

```
cd ~/esp/esp-idf
./install.sh esp32
```

## Activate the environment

Once the IDF is installed, the IDF environment can be activated for a terminal
session

```
. $HOME/esp/esp-idf/export.sh
```


## Building

With the IDF environment active, change directories to the esp32app (this) directory. Then build the project

```
idf.py build
```

## Flash the board

Connect the board to the computer using a USB cable, then run

```
idf.py flash
```

to program the board. It should reboot the board and the new program will be running.

## Open the console to monitor the log output

Open the monitor to see the logging output

```
idf.py monitor
```

The commands can be combined, to compile, flash, and open the monitor

```
idf.py build flash monitor
```
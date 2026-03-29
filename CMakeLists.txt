cmake_minimum_required(VERSION 3.20.0)
find_package(Zephyr REQUIRED HINTS $ENV{ZEPHYR_BASE})

project(iStim)

target_sources(app PRIVATE src/main.c)
zephyr_library_include_directories(src/BSP)
zephyr_library_include_directories(src/Drivers)
zephyr_library_include_directories(src/Include)
target_sources(app PRIVATE
    src/BSP/UART.c;
    src/BSP/USB_UART.c;
    src/BSP/IO.c
    src/BSP/Encoder.c
    src/BSP/I2C.c
    src/BSP/SPI.c
    src/BSP/PWM.c
    src/Drivers/LIS2DU12.c
    src/Drivers/STUSB4500.c
    src/Drivers/LT1257S.c
    src/Drivers/MAX17049.c
    src/Drivers/DT010ATFT.c
)
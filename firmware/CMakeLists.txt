cmake_minimum_required(VERSION 3.13)
include(${PICO_SDK_PATH}/external/pico_sdk_import.cmake)
project(firmware)
pico_sdk_init()

file(GLOB_RECURSE SRC "src/*.cpp" "src/*.c")

add_executable(${PROJECT_NAME} ${SRC})

target_link_libraries(${PROJECT_NAME} pico_stdlib hardware_adc hardware_dma pico_multicore pico_unique_id tinyusb_device tinyusb_board)

target_include_directories(${PROJECT_NAME} PRIVATE "lib/" "src/")

pico_enable_stdio_usb(${PROJECT_NAME} 0)
pico_enable_stdio_uart(${PROJECT_NAME} 0)
pico_add_extra_outputs(${PROJECT_NAME})
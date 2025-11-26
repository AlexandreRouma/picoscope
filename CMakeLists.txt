cmake_minimum_required(VERSION 3.13)
project(gltest)

file(GLOB_RECURSE SRC "src/*.cpp" "src/*.c" "vendor/*.cpp" "vendor/*.c" "crt/*.cpp")

add_executable(${PROJECT_NAME} ${SRC})

target_include_directories(${PROJECT_NAME} PRIVATE "src/")
target_include_directories(${PROJECT_NAME} PRIVATE "vendor/")

target_compile_options(${PROJECT_NAME} PRIVATE /std:c++20)

if (MSVC)
    # OpenGL
    find_package(OpenGL REQUIRED)
    target_link_libraries(${PROJECT_NAME} PUBLIC OpenGL::GL)

    # GLFW3
    find_package(glfw3 CONFIG REQUIRED)
    target_link_libraries(${PROJECT_NAME} PUBLIC glfw)

    # RtAudio
    find_package(portaudio CONFIG REQUIRED)
    target_link_libraries(${PROJECT_NAME} PRIVATE portaudio)

    # Volk
    target_link_directories(${PROJECT_NAME} PUBLIC "C:/Program Files/PothosSDR/lib/")
    target_include_directories(${PROJECT_NAME} PUBLIC "C:/Program Files/PothosSDR/include/")
    target_link_libraries(${PROJECT_NAME} PUBLIC volk)

    # LibUSB
    find_package(PkgConfig REQUIRED)
    pkg_check_modules(libusb REQUIRED IMPORTED_TARGET libusb-1.0)
    target_link_libraries(${PROJECT_NAME} PRIVATE PkgConfig::libusb)

else()
    find_package(PkgConfig)
    find_package(OpenGL REQUIRED)

    pkg_check_modules(GLFW3 REQUIRED glfw3)
    pkg_check_modules(PORTAUDIO REQUIRED portaudio-2.0)
    pkg_check_modules(VOLK REQUIRED volk)
    pkg_check_modules(LIBUSB REQUIRED libusb-1.0)

    target_include_directories(${PROJECT_NAME} PUBLIC
        ${OPENGL_INCLUDE_DIRS}
        ${GLFW3_INCLUDE_DIRS}
        ${PORTAUDIO_INCLUDE_DIRS}
        ${VOLK_INCLUDE_DIRS}
        ${LIBUSB_INCLUDE_DIRS}
    )
    
    target_link_directories(${PROJECT_NAME} PUBLIC
        ${OPENGL_LIBRARY_DIRS}
        ${GLFW3_LIBRARY_DIRS}
        ${PORTAUDIO_LIBRARY_DIRS}
        ${VOLK_LIBRARY_DIRS}
        ${LIBUSB_LIBRARY_DIRS}
    )

    target_link_libraries(${PROJECT_NAME} PUBLIC
        ${OPENGL_LIBRARIES}
        ${GLFW3_LIBRARIES}
        ${PORTAUDIO_LIBRARIES}
        ${VOLK_LIBRARIES}
        ${LIBUSB_LIBRARIES}
    )

    if (${CMAKE_SYSTEM_NAME} MATCHES "Linux")
        target_link_libraries(${PROJECT_NAME} PUBLIC stdc++fs)
    endif ()
endif ()

# cmake .. "-DCMAKE_TOOLCHAIN_FILE=C:/dev/vcpkg/scripts/buildsystems/vcpkg.cmake"
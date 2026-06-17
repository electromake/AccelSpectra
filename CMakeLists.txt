cmake_minimum_required(VERSION 3.28)

project(accel_spectra LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_AUTOMOC ON)

option(ACCEL_SPECTRA_WARNINGS_AS_ERRORS "Treat compiler warnings as errors" OFF)
option(ACCEL_SPECTRA_ENABLE_ASAN "Enable AddressSanitizer" OFF)
option(ACCEL_SPECTRA_ENABLE_UBSAN "Enable UndefinedBehaviorSanitizer" OFF)
option(ACCEL_SPECTRA_ENABLE_TSAN "Enable ThreadSanitizer" OFF)

# QT
find_package(Qt6 REQUIRED COMPONENTS Core)
find_package(Qt6 REQUIRED COMPONENTS Widgets)
find_package(Qt6 REQUIRED COMPONENTS SerialPort)
find_package(Qt6 REQUIRED COMPONENTS Charts)

# PkgConfig
find_package(PkgConfig REQUIRED)
pkg_check_modules(FFTW3 REQUIRED IMPORTED_TARGET fftw3)

function(accel_spectra_set_warnings target)
    target_compile_options(${target} PRIVATE
        $<$<CXX_COMPILER_ID:GNU,Clang,AppleClang>:-Wall -Wextra -Wpedantic>
    )

    if(ACCEL_SPECTRA_WARNINGS_AS_ERRORS)
        target_compile_options(${target} PRIVATE
            $<$<CXX_COMPILER_ID:GNU,Clang,AppleClang>:-Werror>
        )
    endif()
endfunction()

function(accel_spectra_set_sanitizers target)
    if(ACCEL_SPECTRA_ENABLE_ASAN AND ACCEL_SPECTRA_ENABLE_TSAN)
        message(FATAL_ERROR "AddressSanitizer and ThreadSanitizer cannot be enabled together")
    endif()

    set(sanitizers "")
    if(ACCEL_SPECTRA_ENABLE_ASAN)
        list(APPEND sanitizers "address")
    endif()
    if(ACCEL_SPECTRA_ENABLE_UBSAN)
        list(APPEND sanitizers "undefined")
    endif()
    if(ACCEL_SPECTRA_ENABLE_TSAN)
        list(APPEND sanitizers "thread")
    endif()

    if(sanitizers)
        list(JOIN sanitizers "," sanitizer_flags)
        target_compile_options(${target} PRIVATE
            $<$<CXX_COMPILER_ID:GNU,Clang,AppleClang>:-fsanitize=${sanitizer_flags}>
        )
        target_link_options(${target} PRIVATE
            $<$<CXX_COMPILER_ID:GNU,Clang,AppleClang>:-fsanitize=${sanitizer_flags}>
        )
    endif()
endfunction()

add_library(accel_spectra_core
    src/data/SPSCVectorCircularBuffer.cpp
    src/data/SignalWindow.cpp
    src/data/Spectrum.cpp
    src/data/SerialParser.cpp
    src/dsp/FFTPipeline.cpp
    src/dsp/WindowBase.cpp
    src/dsp/BlackmanWindow.cpp
    src/dsp/HammingWindow.cpp
    src/dsp/HannWindow.cpp
    src/dsp/RectangularWindow.cpp
    src/dsp/DSP.cpp
    src/device/SerialWorker.cpp
    src/device/USBAccelerometer.cpp
    src/services/AppController.cpp
)

target_include_directories(accel_spectra_core PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/src
    ${CMAKE_CURRENT_SOURCE_DIR}/src/data
    ${CMAKE_CURRENT_SOURCE_DIR}/src/dsp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/device
    ${CMAKE_CURRENT_SOURCE_DIR}/src/services
)

target_link_libraries(accel_spectra_core PUBLIC
    Qt6::Core
    Qt6::SerialPort
    PkgConfig::FFTW3
)

accel_spectra_set_warnings(accel_spectra_core)
accel_spectra_set_sanitizers(accel_spectra_core)

add_executable(accel_spectra
    src/main.cpp
    src/ui/MainWindow.cpp
)

target_link_libraries(accel_spectra PRIVATE
    accel_spectra_core
    Qt6::Widgets
    Qt6::Charts
)

target_include_directories(accel_spectra PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/src/ui
)

accel_spectra_set_warnings(accel_spectra)
accel_spectra_set_sanitizers(accel_spectra)

include(CTest)
if(BUILD_TESTING)
    find_package(GTest REQUIRED)

    add_executable(accel_spectra_tests
        tests/main.cpp
        tests/tests_app_controller.cpp
        tests/tests_fft_pipeline.cpp
        tests/tests_signal_window.cpp
        tests/tests_spectrum.cpp
        tests/tests_vector_circular_buffer.cpp
        tests/tests_serial_parser.cpp
        tests/tests_window.cpp
    )

    target_link_libraries(accel_spectra_tests PRIVATE
        accel_spectra_core
        GTest::gtest
    )

    accel_spectra_set_warnings(accel_spectra_tests)
    accel_spectra_set_sanitizers(accel_spectra_tests)

    add_test(NAME accel_spectra_tests COMMAND accel_spectra_tests)
    set_tests_properties(accel_spectra_tests PROPERTIES
        ENVIRONMENT "LD_LIBRARY_PATH=/lib/x86_64-linux-gnu:/usr/lib/x86_64-linux-gnu")
endif()

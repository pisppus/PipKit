file(GLOB_RECURSE srcs
    "${CMAKE_CURRENT_LIST_DIR}/*.cpp"
    "${CMAKE_CURRENT_LIST_DIR}/*.S")

idf_component_register(
    SRCS ${srcs}
    INCLUDE_DIRS "."
    REQUIRES
        pipcore
    PRIV_REQUIRES
        esp_timer
        esp_driver_uart
        esp_driver_usb_serial_jtag
        esp_driver_ledc
        esp_hw_support
        freertos
)

set(pipkit_compile_opts
    -O2
    -fno-math-errno
    -fno-trapping-math
    -ffp-contract=fast
    -fstrict-aliasing
    $<$<COMPILE_LANGUAGE:CXX>:-std=gnu++2b>
)
if(IDF_TARGET STREQUAL "esp32" OR IDF_TARGET STREQUAL "esp32s2" OR IDF_TARGET STREQUAL "esp32s3")
    list(APPEND pipkit_compile_opts -mtext-section-literals)
endif()

target_compile_options(${COMPONENT_LIB} PRIVATE ${pipkit_compile_opts})
target_link_libraries(${COMPONENT_LIB} INTERFACE "-u pipkit_memory_hooks_link")

add_executable(memquest
    main.c
    benchmark.c
    measurement.c
    power_monitor.c
    coremark_runner.c
    tft.c
    joystick.c
    ui.c
    storage.c
    media.c

    fatfs/ff.c
    fatfs/diskio.c

    coremark/core_list_join.c
    coremark/core_matrix.c
    coremark/core_state.c
    coremark/core_util.c
    coremark/core_portme.c
)

target_include_directories(memquest PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}
    ${CMAKE_CURRENT_SOURCE_DIR}/coremark
    ${CMAKE_CURRENT_SOURCE_DIR}/fatfs
)

target_compile_options(memquest PRIVATE
    -O2
    -fno-lto
)

target_compile_definitions(memquest PRIVATE
    MULTITHREAD=1
    ITERATIONS=5000
    PERFORMANCE_RUN=1
    COREMARK_STANDALONE=0
    BENCHMARK_IN_SRAM=0
)

target_link_libraries(memquest PRIVATE
    pico_stdlib
    hardware_timer
    hardware_sync
    hardware_clocks
    hardware_spi
    hardware_adc
    hardware_pwm
    pico_bootrom
    m
)

pico_enable_stdio_uart(memquest 1)
pico_enable_stdio_usb(memquest 0)

pico_add_extra_outputs(memquest)
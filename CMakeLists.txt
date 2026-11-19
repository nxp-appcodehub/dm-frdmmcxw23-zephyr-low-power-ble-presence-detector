# SPDX-License-Identifier: Apache-2.0

cmake_minimum_required(VERSION 3.20.0)
find_package(Zephyr REQUIRED HINTS $ENV{ZEPHYR_BASE})
project(TMF8820x_BLE)

FILE(GLOB app_sources src/*.c)
target_sources(app PRIVATE ${app_sources}
    src/TMF882x/sfe_zephyr.c
    src/TMF882x/sfe_zephyr.h
    src/TMF882x/qwiic_tmf882x_zephyr.h
    src/TMF882x/qwiic_tmf882x_zephyr.c
    src/TMF882x/sfe_zephyr_shim.c
    src/TMF882x/sfe_zephyr_shim.h
    src/TMF882x/tmf882x_clock_correction.c    
    src/TMF882x/tmf882x_interface.c  
    src/TMF882x/tmf882x_interface.h
    src/TMF882x/tmf882x_mode.c  
    src/TMF882x/tmf882x_mode_app.c  
    src/TMF882x/tmf882x_mode_bl.c  
    src/TMF882x/tof_bin_image.c  
    src/TMF882x/tof_bin_image.h  
    src/TMF882x/tof_factory_cal.h  
    src/TMF882x/intel_hex_interpreter.c  
    src/TMF882x/mcu_tmf882x_config.h
    src/TMF882x/inc/intel_hex_interpreter.h  
    src/TMF882x/inc/tmf8x2x_application_registers.h  
    src/TMF882x/inc/tmf8x2x_config_page_common.h  
    src/TMF882x/inc/tmf8x2x_config_page_factory.h  
    src/TMF882x/inc/tmf8x2x_config_page_SPAD.h  
    src/TMF882x/inc/tmf8x2x_electrical_calibration.h  
    src/TMF882x/inc/tmf8x2x_histogram_registers.h  
    src/TMF882x/inc/tmf8x2x_result_registers.h  
    src/TMF882x/inc/tmf8x2x_statistic_registers.h  
    src/TMF882x/inc/tmf882x.h  
    src/TMF882x/inc/tmf882x_clock_correction.h  
    src/TMF882x/inc/tmf882x_host_interface.h  
    src/TMF882x/inc/tmf882x_mode.h  
    src/TMF882x/inc/tmf882x_mode_app.h  
    src/TMF882x/inc/tmf882x_mode_app_ioctl.h  
    src/TMF882x/inc/tmf882x_mode_app_protocol.h  
    src/TMF882x/inc/tmf882x_mode_bl.h
    src/tmf882x_zephyr.c
    src/tmf882x_zephyr.h  )

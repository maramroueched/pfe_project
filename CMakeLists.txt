cmake_minimum_required(VERSION 3.20)

project(pfe_project LANGUAGES C ASM)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS ON)

set(MCU_FLAGS
    -mcpu=cortex-m4
    -mthumb
    -mfpu=fpv4-sp-d16
    -mfloat-abi=hard
)

# Preprocessor definitions
add_compile_definitions(
    USE_HAL_DRIVER
    STM32F407xx
)

# Include directories
include_directories(
    Core/Inc
    App/Inc
    Config
    Fault/Inc
    Drivers/BSP/Inc
    Drivers/STM32F4xx_HAL_Driver/Inc
    Drivers/STM32F4xx_HAL_Driver/Inc/Legacy
    Drivers/CMSIS/Device/ST/STM32F4xx/Include
    Drivers/CMSIS/Include
    Drivers/Sensors
    Drivers/Actuators
    Services/ECU_BCM/inc
    Services/ECU_BCM/src
    Services/ECU_BCM/tasks/detecteur_de_pluie/inc
    Services/ECU_BCM/tasks/detecteur_de_pluie/src
    Services/ECU_BCM/tasks/verrouillage/inc
    Services/ECU_BCM/tasks/verrouillage/src
    Services/ECU_BCM/tasks/headlight_controller/inc
    Services/ECU_BCM/tasks/headlight_controller/src
    Services/ECU_BCM/tasks/lighting_controller/inc
    Services/ECU_BCM/tasks/lighting_controller/src
    Services/ECU_BCM/tasks/indicator_controller/inc
    Services/ECU_BCM/tasks/indicator_controller/src
    Services/ECU_BCM/tasks/horn_controller/inc
    Services/ECU_BCM/tasks/horn_controller/src
    Drivers/Sensors/rain_sensor
    Drivers/Actuators/rain_wiper
    Middlewares/Third_Party/FreeRTOS/Source/include
    Middlewares/Third_Party/FreeRTOS/Source/CMSIS_RTOS_V2
    Middlewares/Third_Party/FreeRTOS/Source/portable/GCC/ARM_CM4F
    Scheduler/Inc
    Power/Inc
    DataBus/Inc
    Services/ECU_ACM/inc
    Services/ECU_ACM/inc
    Services/ECU_SEAT/inc
    Protocol/Inc
)

# Scheduler sources
set(SCHEDULER_SOURCES
    Scheduler/Src/scheduler.c
    Scheduler/Src/rm_scheduler.c
    Scheduler/Src/edf_scheduler.c
    Scheduler/Src/cbs_scheduler.c
    Scheduler/Src/wcet_monitor.c
)

# Core source files
set(CORE_SOURCES
    Core/Src/main.c
    Core/Src/freertos.c
    Core/Src/gpio.c
    Core/Src/tim.c
    Core/Src/adc.c
    Core/Src/i2c.c
    Core/Src/stm32f4xx_hal_msp.c
    Core/Src/stm32f4xx_hal_timebase_tim.c
    Core/Src/stm32f4xx_it.c
    Core/Src/syscalls.c
    Core/Src/sysmem.c
    Core/Src/usart.c
    Core/Src/system_stm32f4xx.c
    App/Src/App_init.c
    App/Src/app_error.c
    Power/Src/power_manager.c
    Power/Src/power_sequences.c
    DataBus/Src/databus.c
    Protocol/Src/protocol_uart.c
    Protocol/Src/crc16.c
    Core/Startup/startup_stm32f407vgtx.s
)

# HAL Driver sources
set(HAL_SOURCES
    Drivers/STM32F4xx_HAL_Driver/Src/stm32f4xx_hal.c
    Drivers/STM32F4xx_HAL_Driver/Src/stm32f4xx_hal_cortex.c
    Drivers/STM32F4xx_HAL_Driver/Src/stm32f4xx_hal_dma.c
    Drivers/STM32F4xx_HAL_Driver/Src/stm32f4xx_hal_dma_ex.c
    Drivers/STM32F4xx_HAL_Driver/Src/stm32f4xx_hal_exti.c
    Drivers/STM32F4xx_HAL_Driver/Src/stm32f4xx_hal_flash.c
    Drivers/STM32F4xx_HAL_Driver/Src/stm32f4xx_hal_flash_ex.c
    Drivers/STM32F4xx_HAL_Driver/Src/stm32f4xx_hal_gpio.c
    Drivers/STM32F4xx_HAL_Driver/Src/stm32f4xx_hal_pwr.c
    Drivers/STM32F4xx_HAL_Driver/Src/stm32f4xx_hal_pwr_ex.c
    Drivers/STM32F4xx_HAL_Driver/Src/stm32f4xx_hal_rcc.c
    Drivers/STM32F4xx_HAL_Driver/Src/stm32f4xx_hal_rcc_ex.c
    Drivers/STM32F4xx_HAL_Driver/Src/stm32f4xx_hal_tim.c
    Drivers/STM32F4xx_HAL_Driver/Src/stm32f4xx_hal_tim_ex.c
    Drivers/STM32F4xx_HAL_Driver/Src/stm32f4xx_hal_uart.c
    Drivers/STM32F4xx_HAL_Driver/Src/stm32f4xx_hal_adc.c
    Drivers/STM32F4xx_HAL_Driver/Src/stm32f4xx_hal_i2c.c
)

# FreeRTOS sources
set(FREERTOS_SOURCES
    Middlewares/Third_Party/FreeRTOS/Source/croutine.c
    Middlewares/Third_Party/FreeRTOS/Source/event_groups.c
    Middlewares/Third_Party/FreeRTOS/Source/list.c
    Middlewares/Third_Party/FreeRTOS/Source/queue.c
    Middlewares/Third_Party/FreeRTOS/Source/stream_buffer.c
    Middlewares/Third_Party/FreeRTOS/Source/tasks.c
    Middlewares/Third_Party/FreeRTOS/Source/timers.c
    Middlewares/Third_Party/FreeRTOS/Source/CMSIS_RTOS_V2/cmsis_os2.c
    Middlewares/Third_Party/FreeRTOS/Source/portable/MemMang/heap_4.c
    Middlewares/Third_Party/FreeRTOS/Source/portable/GCC/ARM_CM4F/port.c
)

# Driver sources (rain sensor + rain wiper)
set(DRIVER_SOURCES
    Drivers/Sensors/door_sensor/door_sensor.c
    Drivers/Sensors/button_headlight/button_headlight.c
    Drivers/Sensors/button_lighting/button_lighting.c
    Drivers/Sensors/button_indicator_left/button_indicator_left.c
    Drivers/Sensors/button_indicator_right/button_indicator_right.c
    Drivers/Sensors/button_horn/button_horn.c
    Drivers/Sensors/rain_sensor/rain_sensor.c
    Drivers/Sensors/vehicle_sensors.c
    Drivers/Actuators/headlight/headlight.c
    Drivers/Actuators/interior_light/interior_light.c
    Drivers/Actuators/indicator_left/indicator_left.c
    Drivers/Actuators/indicator_right/indicator_right.c
    Drivers/Actuators/buzzer/buzzer.c
    Drivers/Actuators/door_locker/door_locker.c
    Drivers/Actuators/rain_wiper/rain_wiper.c
    Drivers/Actuators/vehicle_actuators.c
    Drivers/BSP/Src/bsp_gpio.c
    Drivers/BSP/Src/bsp_timer.c
    Drivers/BSP/Src/bsp_uart.c
)

# Fault manager sources
set(FAULT_SOURCES
    Fault/Src/fault_manager.c
    Fault/Src/fault.c
    Fault/Src/safe_state.c
)

# ECU module sources
set(ECU_SOURCES
    Services/ECU_BCM/src/ecu_bcm.c
    Services/ECU_BCM/tasks/detecteur_de_pluie/src/detecteur_de_pluie.c
    Services/ECU_BCM/tasks/verrouillage/src/verrouillage.c
    Services/ECU_BCM/tasks/headlight_controller/src/headlight_controller.c
    Services/ECU_BCM/tasks/lighting_controller/src/lighting_controller.c
    Services/ECU_BCM/tasks/indicator_controller/src/indicator_controller.c
    Services/ECU_BCM/tasks/horn_controller/src/horn_controller.c
)

# Combine all sources
set(ALL_SOURCES
    ${CORE_SOURCES}
    ${HAL_SOURCES}
    ${FREERTOS_SOURCES}
    ${DRIVER_SOURCES}
    ${ECU_SOURCES}
    ${FAULT_SOURCES}
    ${SCHEDULER_SOURCES}
)

# Create executable
add_executable(pfe_project.elf ${ALL_SOURCES})

target_compile_options(pfe_project.elf PRIVATE
    ${MCU_FLAGS}
    -g3
    -O0
    -Wall
    -ffunction-sections
    -fdata-sections
    -fstack-usage
    -fcyclomatic-complexity
)

target_link_options(pfe_project.elf PRIVATE
    ${MCU_FLAGS}
    -T${CMAKE_SOURCE_DIR}/STM32F407VGTX_FLASH.ld
    -Wl,--gc-sections
    -Wl,-Map=${CMAKE_BINARY_DIR}/pfe_project.map
    --specs=nano.specs
    --specs=nosys.specs
)

# Generate additional outputs
add_custom_command(TARGET pfe_project.elf POST_BUILD
    COMMAND ${CMAKE_OBJCOPY} -O ihex $<TARGET_FILE:pfe_project.elf> pfe_project.hex
    COMMAND ${CMAKE_OBJCOPY} -O binary $<TARGET_FILE:pfe_project.elf> pfe_project.bin
    COMMAND ${CMAKE_SIZE} $<TARGET_FILE:pfe_project.elf>
    WORKING_DIRECTORY ${CMAKE_BINARY_DIR}
)

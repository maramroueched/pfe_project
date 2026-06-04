################################################################################
# Automatically-generated file. Do not edit!
# Toolchain: GNU Tools for STM32 (13.3.rel1)
################################################################################

# Add inputs and outputs from these tool invocations to the build variables 
C_SRCS += \
../Drivers/Sensors/rain_sensor/rain_sensor.c 

OBJS += \
./Drivers/Sensors/rain_sensor/rain_sensor.o 

C_DEPS += \
./Drivers/Sensors/rain_sensor/rain_sensor.d 


# Each subdirectory must supply rules for building sources it contributes
Drivers/Sensors/rain_sensor/%.o Drivers/Sensors/rain_sensor/%.su Drivers/Sensors/rain_sensor/%.cyclo: ../Drivers/Sensors/rain_sensor/%.c Drivers/Sensors/rain_sensor/subdir.mk
	arm-none-eabi-gcc "$<" -mcpu=cortex-m4 -std=gnu11 -g3 -DDEBUG -DUSE_HAL_DRIVER -DSTM32F407xx -c -I../Core/Inc -I../Drivers/STM32F4xx_HAL_Driver/Inc -I../Drivers/STM32F4xx_HAL_Driver/Inc/Legacy -I../Drivers/CMSIS/Device/ST/STM32F4xx/Include -I../Drivers/CMSIS/Include -I../Middlewares/Third_Party/FreeRTOS/Source/include -I../Middlewares/Third_Party/FreeRTOS/Source/CMSIS_RTOS_V2 -I../Middlewares/Third_Party/FreeRTOS/Source/portable/GCC/ARM_CM4F -O0 -ffunction-sections -fdata-sections -Wall -fstack-usage -fcyclomatic-complexity -MMD -MP -MF"$(@:%.o=%.d)" -MT"$@" --specs=nano.specs -mfpu=fpv4-sp-d16 -mfloat-abi=hard -mthumb -o "$@"

clean: clean-Drivers-2f-Sensors-2f-rain_sensor

clean-Drivers-2f-Sensors-2f-rain_sensor:
	-$(RM) ./Drivers/Sensors/rain_sensor/rain_sensor.cyclo ./Drivers/Sensors/rain_sensor/rain_sensor.d ./Drivers/Sensors/rain_sensor/rain_sensor.o ./Drivers/Sensors/rain_sensor/rain_sensor.su

.PHONY: clean-Drivers-2f-Sensors-2f-rain_sensor


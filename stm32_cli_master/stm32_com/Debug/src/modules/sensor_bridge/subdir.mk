################################################################################
# Automatically-generated file. Do not edit!
# Toolchain: GNU Tools for STM32 (14.3.rel1)
################################################################################

# Add inputs and outputs from these tool invocations to the build variables 
C_SRCS += \
../src/modules/sensor_bridge/sensor_bridge.c 

OBJS += \
./src/modules/sensor_bridge/sensor_bridge.o 

C_DEPS += \
./src/modules/sensor_bridge/sensor_bridge.d 


# Each subdirectory must supply rules for building sources it contributes
src/modules/sensor_bridge/%.o src/modules/sensor_bridge/%.su src/modules/sensor_bridge/%.cyclo: ../src/modules/sensor_bridge/%.c src/modules/sensor_bridge/subdir.mk
	arm-none-eabi-gcc "$<" -mcpu=cortex-m3 -std=gnu11 -g3 -DDEBUG -DUSE_HAL_DRIVER -DSTM32F103xB -c -I../Core/Inc -I../Drivers/STM32F1xx_HAL_Driver/Inc -I../Drivers/STM32F1xx_HAL_Driver/Inc/Legacy -I../Drivers/CMSIS/Device/ST/STM32F1xx/Include -I../Drivers/CMSIS/Include -I../Application/slave_control_app -I../Application/cli_app -I../Application/led_app -I../Middleware/ringbuffer -I../Middleware/message_manager -I../Middleware/protocol -I../Middleware/param -I../Middleware/device_manager -I../Middleware/command_router -I../BSP/uart_port -I../BSP/spi_port -I../BSP/i2c_port -I../BSP/gpio_port -I../BSP/board_config -I../BSP/console_port -I../BSP/system_time_port -I../Device_Driver/stm32_uart_driver -I../Device_Driver/stm32_spi_driver -I../Device_Driver/stm32_i2c_driver -I../Device_Driver/stm32_gpio_driver -I../Device_Driver/stm32_time_driver -Os -ffunction-sections -fdata-sections -Wall -fstack-usage -fcyclomatic-complexity -MMD -MP -MF"$(@:%.o=%.d)" -MT"$@" --specs=nano.specs -mfloat-abi=soft -mthumb -o "$@"

clean: clean-src-2f-modules-2f-sensor_bridge

clean-src-2f-modules-2f-sensor_bridge:
	-$(RM) ./src/modules/sensor_bridge/sensor_bridge.cyclo ./src/modules/sensor_bridge/sensor_bridge.d ./src/modules/sensor_bridge/sensor_bridge.o ./src/modules/sensor_bridge/sensor_bridge.su

.PHONY: clean-src-2f-modules-2f-sensor_bridge


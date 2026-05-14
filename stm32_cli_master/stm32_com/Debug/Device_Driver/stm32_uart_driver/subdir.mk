################################################################################
# Automatically-generated file. Do not edit!
# Toolchain: GNU Tools for STM32 (14.3.rel1)
################################################################################

# Add inputs and outputs from these tool invocations to the build variables 
C_SRCS += \
../Device_Driver/stm32_uart_driver/stm32_uart_driver.c 

OBJS += \
./Device_Driver/stm32_uart_driver/stm32_uart_driver.o 

C_DEPS += \
./Device_Driver/stm32_uart_driver/stm32_uart_driver.d 


# Each subdirectory must supply rules for building sources it contributes
Device_Driver/stm32_uart_driver/%.o Device_Driver/stm32_uart_driver/%.su Device_Driver/stm32_uart_driver/%.cyclo: ../Device_Driver/stm32_uart_driver/%.c Device_Driver/stm32_uart_driver/subdir.mk
	arm-none-eabi-gcc "$<" -mcpu=cortex-m3 -std=gnu11 -g3 -DDEBUG -DUSE_HAL_DRIVER -DSTM32F103xB -c -I../Core/Inc -I../Drivers/STM32F1xx_HAL_Driver/Inc -I../Drivers/STM32F1xx_HAL_Driver/Inc/Legacy -I../Drivers/CMSIS/Device/ST/STM32F1xx/Include -I../Drivers/CMSIS/Include -I../Application/slave_control_app -I../Application/cli_app -I../Application/led_app -I../Application/gps_app -I../Middleware/ringbuffer -I../Middleware/message_manager -I../Middleware/protocol -I../Middleware/param -I../Middleware/device_manager -I../Application/command_router -I../BSP/uart_port -I../BSP/spi_port -I../BSP/i2c_port -I../BSP/gpio_port -I../BSP/board_config -I../BSP/console_port -I../BSP/system_time_port -I../Device_Driver/stm32_uart_driver -I../Device_Driver/stm32_spi_driver -I../Device_Driver/stm32_i2c_driver -I../Device_Driver/stm32_gpio_driver -I../Device_Driver/stm32_time_driver -Os -ffunction-sections -fdata-sections -Wall -fstack-usage -fcyclomatic-complexity -MMD -MP -MF"$(@:%.o=%.d)" -MT"$@" --specs=nano.specs -mfloat-abi=soft -mthumb -o "$@"

clean: clean-Device_Driver-2f-stm32_uart_driver

clean-Device_Driver-2f-stm32_uart_driver:
	-$(RM) ./Device_Driver/stm32_uart_driver/stm32_uart_driver.cyclo ./Device_Driver/stm32_uart_driver/stm32_uart_driver.d ./Device_Driver/stm32_uart_driver/stm32_uart_driver.o ./Device_Driver/stm32_uart_driver/stm32_uart_driver.su

.PHONY: clean-Device_Driver-2f-stm32_uart_driver


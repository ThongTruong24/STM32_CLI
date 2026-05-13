################################################################################
# Automatically-generated file. Do not edit!
# Toolchain: GNU Tools for STM32 (14.3.rel1)
################################################################################

# Add inputs and outputs from these tool invocations to the build variables 
C_SRCS += \
../platforms/stm32/hal/stm32_gpio.c \
../platforms/stm32/hal/stm32_i2c.c \
../platforms/stm32/hal/stm32_spi.c \
../platforms/stm32/hal/stm32_uart.c 

OBJS += \
./platforms/stm32/hal/stm32_gpio.o \
./platforms/stm32/hal/stm32_i2c.o \
./platforms/stm32/hal/stm32_spi.o \
./platforms/stm32/hal/stm32_uart.o 

C_DEPS += \
./platforms/stm32/hal/stm32_gpio.d \
./platforms/stm32/hal/stm32_i2c.d \
./platforms/stm32/hal/stm32_spi.d \
./platforms/stm32/hal/stm32_uart.d 


# Each subdirectory must supply rules for building sources it contributes
platforms/stm32/hal/%.o platforms/stm32/hal/%.su platforms/stm32/hal/%.cyclo: ../platforms/stm32/hal/%.c platforms/stm32/hal/subdir.mk
	arm-none-eabi-gcc "$<" -mcpu=cortex-m3 -std=gnu11 -g3 -DDEBUG -DUSE_HAL_DRIVER -DSTM32F103xB -c -I../Core/Inc -I../Drivers/STM32F1xx_HAL_Driver/Inc -I../Drivers/STM32F1xx_HAL_Driver/Inc/Legacy -I../Drivers/CMSIS/Device/ST/STM32F1xx/Include -I../Drivers/CMSIS/Include -I../Application/slave_control_app -I../Application/cli_app -I../Application/led_app -I../Middleware/ringbuffer -I../Middleware/message_manager -I../Middleware/protocol -I../Middleware/param -I../Middleware/device_manager -I../Middleware/command_router -I../BSP/uart_port -I../BSP/spi_port -I../BSP/i2c_port -I../BSP/gpio_port -I../BSP/board_config -I../BSP/console_port -I../BSP/system_time_port -I../Device_Driver/stm32_uart_driver -I../Device_Driver/stm32_spi_driver -I../Device_Driver/stm32_i2c_driver -I../Device_Driver/stm32_gpio_driver -I../Device_Driver/stm32_time_driver -Os -ffunction-sections -fdata-sections -Wall -fstack-usage -fcyclomatic-complexity -MMD -MP -MF"$(@:%.o=%.d)" -MT"$@" --specs=nano.specs -mfloat-abi=soft -mthumb -o "$@"

clean: clean-platforms-2f-stm32-2f-hal

clean-platforms-2f-stm32-2f-hal:
	-$(RM) ./platforms/stm32/hal/stm32_gpio.cyclo ./platforms/stm32/hal/stm32_gpio.d ./platforms/stm32/hal/stm32_gpio.o ./platforms/stm32/hal/stm32_gpio.su ./platforms/stm32/hal/stm32_i2c.cyclo ./platforms/stm32/hal/stm32_i2c.d ./platforms/stm32/hal/stm32_i2c.o ./platforms/stm32/hal/stm32_i2c.su ./platforms/stm32/hal/stm32_spi.cyclo ./platforms/stm32/hal/stm32_spi.d ./platforms/stm32/hal/stm32_spi.o ./platforms/stm32/hal/stm32_spi.su ./platforms/stm32/hal/stm32_uart.cyclo ./platforms/stm32/hal/stm32_uart.d ./platforms/stm32/hal/stm32_uart.o ./platforms/stm32/hal/stm32_uart.su

.PHONY: clean-platforms-2f-stm32-2f-hal


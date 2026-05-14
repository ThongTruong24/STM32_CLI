################################################################################
# Automatically-generated file. Do not edit!
# Toolchain: GNU Tools for STM32 (14.3.rel1)
################################################################################

# Add inputs and outputs from these tool invocations to the build variables 
C_SRCS += \
../BSP/board_config/board_config.c 

OBJS += \
./BSP/board_config/board_config.o 

C_DEPS += \
./BSP/board_config/board_config.d 


# Each subdirectory must supply rules for building sources it contributes
BSP/board_config/%.o BSP/board_config/%.su BSP/board_config/%.cyclo: ../BSP/board_config/%.c BSP/board_config/subdir.mk
	arm-none-eabi-gcc "$<" -mcpu=cortex-m3 -std=gnu11 -g3 -DDEBUG -DUSE_HAL_DRIVER -DSTM32F103xB -c -I../Core/Inc -I../Drivers/STM32F1xx_HAL_Driver/Inc -I../Drivers/STM32F1xx_HAL_Driver/Inc/Legacy -I../Drivers/CMSIS/Device/ST/STM32F1xx/Include -I../Drivers/CMSIS/Include -I../Application/slave_control_app -I../Application/cli_app -I../Application/led_app -I../Application/gps_app -I../Middleware/ringbuffer -I../Middleware/message_manager -I../Middleware/protocol -I../Middleware/param -I../Middleware/device_manager -I../Application/command_router -I../BSP/uart_port -I../BSP/spi_port -I../BSP/i2c_port -I../BSP/gpio_port -I../BSP/board_config -I../BSP/console_port -I../BSP/system_time_port -I../Device_Driver/stm32_uart_driver -I../Device_Driver/stm32_spi_driver -I../Device_Driver/stm32_i2c_driver -I../Device_Driver/stm32_gpio_driver -I../Device_Driver/stm32_time_driver -Os -ffunction-sections -fdata-sections -Wall -fstack-usage -fcyclomatic-complexity -MMD -MP -MF"$(@:%.o=%.d)" -MT"$@" --specs=nano.specs -mfloat-abi=soft -mthumb -o "$@"

clean: clean-BSP-2f-board_config

clean-BSP-2f-board_config:
	-$(RM) ./BSP/board_config/board_config.cyclo ./BSP/board_config/board_config.d ./BSP/board_config/board_config.o ./BSP/board_config/board_config.su

.PHONY: clean-BSP-2f-board_config


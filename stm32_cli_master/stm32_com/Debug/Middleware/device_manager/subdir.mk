################################################################################
# Automatically-generated file. Do not edit!
# Toolchain: GNU Tools for STM32 (14.3.rel1)
################################################################################

# Add inputs and outputs from these tool invocations to the build variables 
C_SRCS += \
../Middleware/device_manager/device_io.c \
../Middleware/device_manager/device_manager.c \
../Middleware/device_manager/protocol_service.c \
../Middleware/device_manager/request_service.c \
../Middleware/device_manager/transport_manager.c 

OBJS += \
./Middleware/device_manager/device_io.o \
./Middleware/device_manager/device_manager.o \
./Middleware/device_manager/protocol_service.o \
./Middleware/device_manager/request_service.o \
./Middleware/device_manager/transport_manager.o 

C_DEPS += \
./Middleware/device_manager/device_io.d \
./Middleware/device_manager/device_manager.d \
./Middleware/device_manager/protocol_service.d \
./Middleware/device_manager/request_service.d \
./Middleware/device_manager/transport_manager.d 


# Each subdirectory must supply rules for building sources it contributes
Middleware/device_manager/%.o Middleware/device_manager/%.su Middleware/device_manager/%.cyclo: ../Middleware/device_manager/%.c Middleware/device_manager/subdir.mk
	arm-none-eabi-gcc "$<" -mcpu=cortex-m3 -std=gnu11 -g3 -DDEBUG -DUSE_HAL_DRIVER -DSTM32F103xB -c -I../Core/Inc -I../Drivers/STM32F1xx_HAL_Driver/Inc -I../Drivers/STM32F1xx_HAL_Driver/Inc/Legacy -I../Drivers/CMSIS/Device/ST/STM32F1xx/Include -I../Drivers/CMSIS/Include -I../Application/slave_control_app -I../Application/cli_app -I../Application/led_app -I../Application/gps_app -I../Middleware/ringbuffer -I../Middleware/message_manager -I../Middleware/protocol -I../Middleware/param -I../Middleware/device_manager -I../Application/command_router -I../BSP/uart_port -I../BSP/spi_port -I../BSP/i2c_port -I../BSP/gpio_port -I../BSP/board_config -I../BSP/console_port -I../BSP/system_time_port -I../Device_Driver/stm32_uart_driver -I../Device_Driver/stm32_spi_driver -I../Device_Driver/stm32_i2c_driver -I../Device_Driver/stm32_gpio_driver -I../Device_Driver/stm32_time_driver -Os -ffunction-sections -fdata-sections -Wall -fstack-usage -fcyclomatic-complexity -MMD -MP -MF"$(@:%.o=%.d)" -MT"$@" --specs=nano.specs -mfloat-abi=soft -mthumb -o "$@"

clean: clean-Middleware-2f-device_manager

clean-Middleware-2f-device_manager:
	-$(RM) ./Middleware/device_manager/device_io.cyclo ./Middleware/device_manager/device_io.d ./Middleware/device_manager/device_io.o ./Middleware/device_manager/device_io.su ./Middleware/device_manager/device_manager.cyclo ./Middleware/device_manager/device_manager.d ./Middleware/device_manager/device_manager.o ./Middleware/device_manager/device_manager.su ./Middleware/device_manager/protocol_service.cyclo ./Middleware/device_manager/protocol_service.d ./Middleware/device_manager/protocol_service.o ./Middleware/device_manager/protocol_service.su ./Middleware/device_manager/request_service.cyclo ./Middleware/device_manager/request_service.d ./Middleware/device_manager/request_service.o ./Middleware/device_manager/request_service.su ./Middleware/device_manager/transport_manager.cyclo ./Middleware/device_manager/transport_manager.d ./Middleware/device_manager/transport_manager.o ./Middleware/device_manager/transport_manager.su

.PHONY: clean-Middleware-2f-device_manager


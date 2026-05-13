################################################################################
# Automatically-generated file. Do not edit!
# Toolchain: GNU Tools for STM32 (14.3.rel1)
################################################################################

# Add inputs and outputs from these tool invocations to the build variables 
C_SRCS += \
../src/driver/uart/drv_uart.c 

OBJS += \
./src/driver/uart/drv_uart.o 

C_DEPS += \
./src/driver/uart/drv_uart.d 


# Each subdirectory must supply rules for building sources it contributes
src/driver/uart/%.o src/driver/uart/%.su src/driver/uart/%.cyclo: ../src/driver/uart/%.c src/driver/uart/subdir.mk
	arm-none-eabi-gcc "$<" -mcpu=cortex-m3 -std=gnu11 -g3 -DDEBUG -DUSE_HAL_DRIVER -DSTM32F103xB -c -I../Core/Inc -I../Drivers/STM32F1xx_HAL_Driver/Inc -I../Drivers/STM32F1xx_HAL_Driver/Inc/Legacy -I../Drivers/CMSIS/Device/ST/STM32F1xx/Include -I../Drivers/CMSIS/Include -I../msg -I../src/system -I../src/lib/ringbuffer -I../src/lib/msgbus -I../src/lib/cli -I../src/lib/protocol -I../src/lib/param -I../src/driver/i2c -I../src/driver/spi -I../src/driver/uart -I../src/driver/led -I../src/modules/commander -I../src/modules/board_link -I../src/modules/led_blink -I../platforms/stm32/board -O0 -ffunction-sections -fdata-sections -Wall -fstack-usage -fcyclomatic-complexity -MMD -MP -MF"$(@:%.o=%.d)" -MT"$@" --specs=nano.specs -mfloat-abi=soft -mthumb -o "$@"

clean: clean-src-2f-driver-2f-uart

clean-src-2f-driver-2f-uart:
	-$(RM) ./src/driver/uart/drv_uart.cyclo ./src/driver/uart/drv_uart.d ./src/driver/uart/drv_uart.o ./src/driver/uart/drv_uart.su

.PHONY: clean-src-2f-driver-2f-uart


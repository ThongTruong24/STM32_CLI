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
	arm-none-eabi-gcc "$<" -mcpu=cortex-m3 -std=gnu11 -g3 -DDEBUG -DUSE_HAL_DRIVER -DSTM32F103xB -c -I../Core/Inc -I../Drivers/STM32F1xx_HAL_Driver/Inc -I../Drivers/STM32F1xx_HAL_Driver/Inc/Legacy -I../Drivers/CMSIS/Device/ST/STM32F1xx/Include -I../Drivers/CMSIS/Include -I../msg -I../src/system -I../src/lib/ringbuffer -I../src/lib/msgbus -I../src/lib/cli -I../src/lib/protocol -I../src/lib/param -I../src/driver/i2c -I../src/driver/spi -I../src/driver/uart -I../src/driver/led -I../src/modules/commander -I../src/modules/board_link -I../src/modules/led_blink -I../platforms/stm32/board -O0 -ffunction-sections -fdata-sections -Wall -fstack-usage -fcyclomatic-complexity -MMD -MP -MF"$(@:%.o=%.d)" -MT"$@" --specs=nano.specs -mfloat-abi=soft -mthumb -o "$@"

clean: clean-platforms-2f-stm32-2f-hal

clean-platforms-2f-stm32-2f-hal:
	-$(RM) ./platforms/stm32/hal/stm32_gpio.cyclo ./platforms/stm32/hal/stm32_gpio.d ./platforms/stm32/hal/stm32_gpio.o ./platforms/stm32/hal/stm32_gpio.su ./platforms/stm32/hal/stm32_i2c.cyclo ./platforms/stm32/hal/stm32_i2c.d ./platforms/stm32/hal/stm32_i2c.o ./platforms/stm32/hal/stm32_i2c.su ./platforms/stm32/hal/stm32_spi.cyclo ./platforms/stm32/hal/stm32_spi.d ./platforms/stm32/hal/stm32_spi.o ./platforms/stm32/hal/stm32_spi.su ./platforms/stm32/hal/stm32_uart.cyclo ./platforms/stm32/hal/stm32_uart.d ./platforms/stm32/hal/stm32_uart.o ./platforms/stm32/hal/stm32_uart.su

.PHONY: clean-platforms-2f-stm32-2f-hal


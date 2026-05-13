################################################################################
# Automatically-generated file. Do not edit!
# Toolchain: GNU Tools for STM32 (14.3.rel1)
################################################################################

# Add inputs and outputs from these tool invocations to the build variables 
C_SRCS += \
../src/modules/led_blink/led_blink.c 

OBJS += \
./src/modules/led_blink/led_blink.o 

C_DEPS += \
./src/modules/led_blink/led_blink.d 


# Each subdirectory must supply rules for building sources it contributes
src/modules/led_blink/%.o src/modules/led_blink/%.su src/modules/led_blink/%.cyclo: ../src/modules/led_blink/%.c src/modules/led_blink/subdir.mk
	arm-none-eabi-gcc "$<" -mcpu=cortex-m3 -std=gnu11 -g3 -DDEBUG -DUSE_HAL_DRIVER -DSTM32F103xB -c -I../Core/Inc -I../Drivers/STM32F1xx_HAL_Driver/Inc -I../Drivers/STM32F1xx_HAL_Driver/Inc/Legacy -I../Drivers/CMSIS/Device/ST/STM32F1xx/Include -I../Drivers/CMSIS/Include -I../msg -I../src/system -I../src/lib/ringbuffer -I../src/lib/msgbus -I../src/lib/cli -I../src/lib/protocol -I../src/lib/param -I../src/driver/i2c -I../src/driver/spi -I../src/driver/uart -I../src/driver/led -I../src/modules/commander -I../src/modules/board_link -I../src/modules/led_blink -I../platforms/stm32/board -O0 -ffunction-sections -fdata-sections -Wall -fstack-usage -fcyclomatic-complexity -MMD -MP -MF"$(@:%.o=%.d)" -MT"$@" --specs=nano.specs -mfloat-abi=soft -mthumb -o "$@"

clean: clean-src-2f-modules-2f-led_blink

clean-src-2f-modules-2f-led_blink:
	-$(RM) ./src/modules/led_blink/led_blink.cyclo ./src/modules/led_blink/led_blink.d ./src/modules/led_blink/led_blink.o ./src/modules/led_blink/led_blink.su

.PHONY: clean-src-2f-modules-2f-led_blink


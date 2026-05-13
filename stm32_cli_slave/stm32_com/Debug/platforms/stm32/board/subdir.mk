################################################################################
# Automatically-generated file. Do not edit!
# Toolchain: GNU Tools for STM32 (14.3.rel1)
################################################################################

# Add inputs and outputs from these tool invocations to the build variables 
C_SRCS += \
../platforms/stm32/board/board_config.c \
../platforms/stm32/board/board_params.c 

OBJS += \
./platforms/stm32/board/board_config.o \
./platforms/stm32/board/board_params.o 

C_DEPS += \
./platforms/stm32/board/board_config.d \
./platforms/stm32/board/board_params.d 


# Each subdirectory must supply rules for building sources it contributes
platforms/stm32/board/%.o platforms/stm32/board/%.su platforms/stm32/board/%.cyclo: ../platforms/stm32/board/%.c platforms/stm32/board/subdir.mk
	arm-none-eabi-gcc "$<" -mcpu=cortex-m3 -std=gnu11 -g3 -DDEBUG -DUSE_HAL_DRIVER -DSTM32F103xB -c -I../Core/Inc -I../Drivers/STM32F1xx_HAL_Driver/Inc -I../Drivers/STM32F1xx_HAL_Driver/Inc/Legacy -I../Drivers/CMSIS/Device/ST/STM32F1xx/Include -I../Drivers/CMSIS/Include -I../msg -I../src/system -I../src/lib/ringbuffer -I../src/lib/msgbus -I../src/lib/cli -I../src/lib/protocol -I../src/lib/param -I../src/driver/i2c -I../src/driver/spi -I../src/driver/uart -I../src/driver/led -I../src/modules/commander -I../src/modules/board_link -I../src/modules/led_blink -I../platforms/stm32/board -O0 -ffunction-sections -fdata-sections -Wall -fstack-usage -fcyclomatic-complexity -MMD -MP -MF"$(@:%.o=%.d)" -MT"$@" --specs=nano.specs -mfloat-abi=soft -mthumb -o "$@"

clean: clean-platforms-2f-stm32-2f-board

clean-platforms-2f-stm32-2f-board:
	-$(RM) ./platforms/stm32/board/board_config.cyclo ./platforms/stm32/board/board_config.d ./platforms/stm32/board/board_config.o ./platforms/stm32/board/board_config.su ./platforms/stm32/board/board_params.cyclo ./platforms/stm32/board/board_params.d ./platforms/stm32/board/board_params.o ./platforms/stm32/board/board_params.su

.PHONY: clean-platforms-2f-stm32-2f-board


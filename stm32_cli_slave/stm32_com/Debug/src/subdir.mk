################################################################################
# User source build rules.
################################################################################

C_SRCS += \
../src/driver/i2c/drv_i2c.c \
../src/driver/led/drv_led.c \
../src/driver/spi/drv_spi.c \
../src/driver/uart/drv_uart.c \
../src/lib/cli/cli.c \
../src/lib/msgbus/msgbus.c \
../src/lib/param/param.c \
../src/lib/protocol/protocol.c \
../src/lib/ringbuffer/ringbuffer.c \
../src/modules/board_link/board_link.c \
../src/modules/commander/commander.c \
../src/modules/led_blink/led_blink.c \
../src/modules/sensor_bridge/sensor_bridge.c \
../src/system/app_main.c

OBJS += \
./src/driver/i2c/drv_i2c.o \
./src/driver/led/drv_led.o \
./src/driver/spi/drv_spi.o \
./src/driver/uart/drv_uart.o \
./src/lib/cli/cli.o \
./src/lib/msgbus/msgbus.o \
./src/lib/param/param.o \
./src/lib/protocol/protocol.o \
./src/lib/ringbuffer/ringbuffer.o \
./src/modules/board_link/board_link.o \
./src/modules/commander/commander.o \
./src/modules/led_blink/led_blink.o \
./src/modules/sensor_bridge/sensor_bridge.o \
./src/system/app_main.o

C_DEPS += \
./src/driver/i2c/drv_i2c.d \
./src/driver/led/drv_led.d \
./src/driver/spi/drv_spi.d \
./src/driver/uart/drv_uart.d \
./src/lib/cli/cli.d \
./src/lib/msgbus/msgbus.d \
./src/lib/param/param.d \
./src/lib/protocol/protocol.d \
./src/lib/ringbuffer/ringbuffer.d \
./src/modules/board_link/board_link.d \
./src/modules/commander/commander.d \
./src/modules/led_blink/led_blink.d \
./src/modules/sensor_bridge/sensor_bridge.d \
./src/system/app_main.d

src/%.o src/%.su src/%.cyclo: ../src/%.c src/subdir.mk
	mkdir -p "$(@D)"
	arm-none-eabi-gcc "$<" -mcpu=cortex-m3 -std=gnu11 -g3 -DDEBUG -DUSE_HAL_DRIVER -DSTM32F103xB -c -I../Core/Inc -I../Drivers/STM32F1xx_HAL_Driver/Inc -I../Drivers/STM32F1xx_HAL_Driver/Inc/Legacy -I../Drivers/CMSIS/Device/ST/STM32F1xx/Include -I../Drivers/CMSIS/Include -I../msg -I../src/system -I../src/lib/ringbuffer -I../src/lib/msgbus -I../src/lib/cli -I../src/lib/protocol -I../src/lib/param -I../src/driver/i2c -I../src/driver/spi -I../src/driver/uart -I../src/driver/led -I../src/modules/commander -I../src/modules/board_link -I../src/modules/led_blink -I../platforms/stm32/board -O0 -ffunction-sections -fdata-sections -Wall -fstack-usage -fcyclomatic-complexity -MMD -MP -MF"$(@:%.o=%.d)" -MT"$@" --specs=nano.specs -mfloat-abi=soft -mthumb -o "$@"

clean: clean-src

clean-src:
	-$(RM) ./src/driver/i2c/drv_i2c.cyclo ./src/driver/i2c/drv_i2c.d ./src/driver/i2c/drv_i2c.o ./src/driver/i2c/drv_i2c.su ./src/driver/led/drv_led.cyclo ./src/driver/led/drv_led.d ./src/driver/led/drv_led.o ./src/driver/led/drv_led.su ./src/driver/spi/drv_spi.cyclo ./src/driver/spi/drv_spi.d ./src/driver/spi/drv_spi.o ./src/driver/spi/drv_spi.su ./src/driver/uart/drv_uart.cyclo ./src/driver/uart/drv_uart.d ./src/driver/uart/drv_uart.o ./src/driver/uart/drv_uart.su ./src/lib/cli/cli.cyclo ./src/lib/cli/cli.d ./src/lib/cli/cli.o ./src/lib/cli/cli.su ./src/lib/msgbus/msgbus.cyclo ./src/lib/msgbus/msgbus.d ./src/lib/msgbus/msgbus.o ./src/lib/msgbus/msgbus.su ./src/lib/param/param.cyclo ./src/lib/param/param.d ./src/lib/param/param.o ./src/lib/param/param.su ./src/lib/protocol/protocol.cyclo ./src/lib/protocol/protocol.d ./src/lib/protocol/protocol.o ./src/lib/protocol/protocol.su ./src/lib/ringbuffer/ringbuffer.cyclo ./src/lib/ringbuffer/ringbuffer.d ./src/lib/ringbuffer/ringbuffer.o ./src/lib/ringbuffer/ringbuffer.su ./src/modules/board_link/board_link.cyclo ./src/modules/board_link/board_link.d ./src/modules/board_link/board_link.o ./src/modules/board_link/board_link.su ./src/modules/commander/commander.cyclo ./src/modules/commander/commander.d ./src/modules/commander/commander.o ./src/modules/commander/commander.su ./src/modules/led_blink/led_blink.cyclo ./src/modules/led_blink/led_blink.d ./src/modules/led_blink/led_blink.o ./src/modules/led_blink/led_blink.su ./src/modules/sensor_bridge/sensor_bridge.cyclo ./src/modules/sensor_bridge/sensor_bridge.d ./src/modules/sensor_bridge/sensor_bridge.o ./src/modules/sensor_bridge/sensor_bridge.su ./src/system/app_main.cyclo ./src/system/app_main.d ./src/system/app_main.o ./src/system/app_main.su

.PHONY: clean-src

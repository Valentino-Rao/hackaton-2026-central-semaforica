PREFIX   = arm-none-eabi-
CC       = $(PREFIX)gcc
OBJCOPY  = $(PREFIX)objcopy
SIZE     = $(PREFIX)size

CFLAGS   = -mcpu=cortex-m3 -mthumb -O2 -g -Wall
CFLAGS  += -Iinclude -Isrc -I. -ICMSIS -ICMSIS/m-profile
CFLAGS  += -IFreeRTOS/include
CFLAGS  += -IFreeRTOS/portable/GCC/ARM_CM3
CFLAGS  += -DSTM32F103xB
CFLAGS  += -ffunction-sections -fdata-sections
CFLAGS  += -MMD -MP

LDFLAGS  = -T ld/STM32F103XB_FLASH.ld -nostartfiles
LDFLAGS += -Wl,--gc-sections -Wl,-Map=app.map

SRCS     = CMSIS/startup_stm32f103xb.s \
           CMSIS/system_stm32f1xx.c \
           src/syscalls.c \
           src/traffic_fsm.c \
           src/audio_driver.c \
           src/adc_stream.c \
           src/autonomous_decision.c \
           src/telemetry.c \
           src/main.c \
           FreeRTOS/list.c \
           FreeRTOS/queue.c \
           FreeRTOS/tasks.c \
           FreeRTOS/timers.c \
           FreeRTOS/event_groups.c \
           FreeRTOS/portable/MemMang/heap_4.c \
           FreeRTOS/portable/GCC/ARM_CM3/port.c

OBJS     = $(SRCS:.c=.o)
OBJS    := $(OBJS:.s=.o)

DEPS     = $(OBJS:.o=.d)

all: app.elf app.bin app.hex
	@echo "=============================================="
	@echo "   COMPILACIÓN EXITOSA - TAMAÑO DEL FIRMWARE  "
	@echo "=============================================="
	$(SIZE) app.elf

app.elf: $(OBJS)
	$(CC) $(CFLAGS) $^ -o $@ $(LDFLAGS)

app.bin: app.elf
	$(OBJCOPY) -O binary $< $@

app.hex: app.elf
	$(OBJCOPY) -O ihex $< $@

%.o: %.c
	$(CC) $(CFLAGS) -c -o $@ $<

%.o: %.s
	$(CC) -c -mcpu=cortex-m3 -mthumb -o $@ $<

-include $(DEPS)

PORT ?= /dev/ttyUSB0

flash: app.elf
	openocd -f interface/stlink.cfg -c "set CPUTAPID 0x2ba01477" -f target/stm32f1x.cfg -c "program app.elf verify reset exit"

flash-uart: app.bin
	@echo "==> Flasheando via UART en $(PORT)..."
	@echo "IMPORTANTE: Asegurate de tener el jumper BOOT0=1 y haber presionado el boton RESET."
	~/.local/bin/stm32loader -p $(PORT) -e -w -v app.bin

clean:
	rm -f $(OBJS) $(DEPS) app.elf app.bin app.hex app.map

dashboard:
	@xdg-open tools/dashboard.html 2>/dev/null || explorer.exe tools/dashboard.html 2>/dev/null || echo "Abrí tools/dashboard.html en Google Chrome o Microsoft Edge"

.PHONY: all flash clean flash-uart dashboard

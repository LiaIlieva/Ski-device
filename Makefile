CROSS ?= arm-none-eabi-
CC     = $(CROSS)gcc
BUILD  = build
INC    = -Iconfig -Ibsp -Idrivers -Iapp -Ithird_party/bmi270 -isystem third_party/cmsis
CPU    = -mcpu=cortex-m0plus -mthumb
WARN   = -Wall -Wextra -Werror -Wshadow -Wundef
CFLAGS = $(CPU) -std=gnu11 -Os -g3 -ffunction-sections -fdata-sections -fno-common -DSTM32C031xx $(WARN) $(INC) $(EXTRA)
LDFLAGS= $(CPU) -nostartfiles --specs=nano.specs --specs=nosys.specs -Tstartup/stm32c031k6.ld -Wl,--gc-sections,-Map=$(BUILD)/fw.map,--print-memory-usage
# make PROVISION=1  -> записва JoinEUI/AppKey от config/lora_credentials.h
ifeq ($(PROVISION),1)
EXTRA += -DPROVISION_KEYS
endif
SRC = $(wildcard app/*.c bsp/*.c drivers/*.c) startup/startup.c third_party/bmi270/bmi270_config.c

all: $(BUILD)/fw.bin

$(BUILD)/fw.elf: $(SRC) $(wildcard */*.h third_party/*/*.h) startup/stm32c031k6.ld Makefile FORCE
	@mkdir -p $(BUILD)
	$(CC) $(CFLAGS) $(SRC) $(LDFLAGS) -o $@

$(BUILD)/fw.bin: $(BUILD)/fw.elf
	$(CROSS)objcopy -O binary $< $@
	$(CROSS)size $<

test:
	@mkdir -p $(BUILD)
	gcc -std=gnu11 -Wall -Wextra -Werror -fsanitize=address,undefined $(INC) tests/test_main.c app/protocol.c app/safety.c app/haptics.c drivers/ubx.c drivers/rak_parse.c -o $(BUILD)/tests
	$(BUILD)/tests

flash: $(BUILD)/fw.bin
	st-flash --reset write $< 0x08000000

clean:
	rm -rf $(BUILD)

FORCE:
.PHONY: all test flash clean FORCE

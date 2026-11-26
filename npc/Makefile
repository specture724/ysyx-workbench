TOPNAME = top
NXDC_FILES = constr/top.nxdc
INC_PATH ?=

VERILATOR = verilator
VERILATOR_CFLAGS += -MMD --build -cc  \
				-O3 --x-assign fast --x-initial fast --noassert \
				--public-flat-rw

BUILD_DIR = ./build
OBJ_DIR = $(BUILD_DIR)/obj_dir
BIN = $(BUILD_DIR)/$(TOPNAME)
ARCH ?=
IMG_ALL ?=
TESTS_DIR = $(AM_HOME)/../am-kernels/tests/cpu-tests
TESTS_BUILD = $(TESTS_DIR)/build
IMG_SRC =  $(TESTS_DIR)/tests
IMG ?= $(TESTS_BUILD)/$(IMG_ALL)-$(ARCH).bin
ARGS ?=

default: $(BIN)

$(shell mkdir -p $(BUILD_DIR))

# constraint file
SRC_AUTO_BIND = $(abspath $(BUILD_DIR)/auto_bind.cpp)
$(SRC_AUTO_BIND): $(NXDC_FILES)
	python3 $(NVBOARD_HOME)/scripts/auto_pin_bind.py $^ $@

# project source
VSRCS = $(shell find $(abspath ./vsrc) \( -name "*.v" -o -name "*.sv" \) | sort)
CSRCS = $(shell find $(abspath ./csrc) -name "*.c" -or -name "*.cc" -or -name "*.cpp")
CSRCS += $(SRC_AUTO_BIND)
CSRCS += $(abspath emu/src/minirvEMU.cpp)
HEADERS = $(wildcard csrc/*.hpp) emu/include/minirvEMU.h

# rules for NVBoard
include $(NVBOARD_HOME)/scripts/nvboard.mk

# rules for verilator
INCFLAGS = $(addprefix -I, $(INC_PATH))
CXXFLAGS += $(INCFLAGS) -I$(abspath emu/include) -DTOP_NAME="\"V$(TOPNAME)\""

$(BIN): $(VSRCS) $(CSRCS) $(HEADERS) $(NVBOARD_ARCHIVE)
	@rm -rf $(OBJ_DIR)
	$(VERILATOR) $(VERILATOR_CFLAGS) \
		--top-module $(TOPNAME) $(VSRCS) $(CSRCS) $(NVBOARD_ARCHIVE) \
		$(addprefix -CFLAGS , $(CXXFLAGS)) $(addprefix -LDFLAGS , $(LDFLAGS)) \
		--Mdir $(OBJ_DIR) --exe -o $(abspath $(BIN))


img: $(IMG_SRC)
	$(MAKE) -C $(TESTS_DIR) ARCH=$(ARCH) ALL=$(IMG_ALL)

bin: $(BIN)

run: bin img
	@$(BIN) $(ARGS) $(IMG)

diff-test: bin img
	@$(BIN) --difftest $(ARGS) $(IMG)

$(BUILD_DIR)/uart_status.o: tests/uart_status.S
	riscv64-linux-gnu-gcc -march=rv32i -mabi=ilp32 -c $< -o $@

$(BUILD_DIR)/uart_status.elf: $(BUILD_DIR)/uart_status.o
	riscv64-linux-gnu-ld -melf32lriscv --no-relax -Ttext=0x80000000 -e _start -o $@ $<

$(BUILD_DIR)/uart_status.bin: $(BUILD_DIR)/uart_status.elf
	riscv64-linux-gnu-objcopy -O binary $< $@

check-uart: $(BIN) $(BUILD_DIR)/uart_status.bin
	$(BIN) --difftest $(BUILD_DIR)/uart_status.bin

$(BUILD_DIR)/timer.o: tests/timer.S
	riscv64-linux-gnu-gcc -march=rv32i -mabi=ilp32 -c $< -o $@

$(BUILD_DIR)/timer.elf: $(BUILD_DIR)/timer.o
	riscv64-linux-gnu-ld -melf32lriscv --no-relax -Ttext=0x80000000 -e _start -o $@ $<

$(BUILD_DIR)/timer.bin: $(BUILD_DIR)/timer.elf
	riscv64-linux-gnu-objcopy -O binary $< $@

check-timer: $(BIN) $(BUILD_DIR)/timer.bin
	$(BIN) --difftest $(BUILD_DIR)/timer.bin

$(BUILD_DIR)/ifu.o: tests/ifu.S
	riscv64-linux-gnu-gcc -march=rv32i -mabi=ilp32 -c $< -o $@

$(BUILD_DIR)/ifu.elf: $(BUILD_DIR)/ifu.o
	riscv64-linux-gnu-ld -melf32lriscv --no-relax -Ttext=0x80000000 -e _start -o $@ $<

$(BUILD_DIR)/ifu.bin: $(BUILD_DIR)/ifu.elf
	riscv64-linux-gnu-objcopy -O binary $< $@

check-ifu: $(BIN) $(BUILD_DIR)/ifu.bin
	$(BIN) --difftest $(BUILD_DIR)/ifu.bin

clean:
	rm -rf $(BUILD_DIR)

all: default

.PHONY: default all clean run diff-test img bin check-uart check-timer check-ifu

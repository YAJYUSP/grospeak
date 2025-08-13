TARGET = main
CC = ../gcc/riscv64-linux-musl-x86_64/bin/riscv64-unknown-linux-musl-gcc
CFLAGS = -mcpu=c906fdv -march=rv64imafdcv0p7xthead -mcmodel=medany -mabi=lp64d
SRC_DIR = ./project
BUILD_DIR = ./build

# 默认目标
all: $(BUILD_DIR)/$(TARGET)

# 创建构建目录
$(BUILD_DIR):
	mkdir -p $(BUILD_DIR)

# 编译main.c
$(BUILD_DIR)/$(TARGET): $(SRC_DIR)/main.c | $(BUILD_DIR)
	$(CC) $(CFLAGS) -o $@ $<

# 清理构建文件
clean:
	rm -rf $(BUILD_DIR)

.PHONY: all clean
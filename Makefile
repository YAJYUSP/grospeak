TARGET = main
CC = ../gcc/riscv64-linux-musl-x86_64/bin/riscv64-unknown-linux-musl-gcc
CFLAGS = -mcpu=c906fdv -march=rv64imafdcv0p7xthead -mcmodel=medany -mabi=lp64d

# FFmpeg配置选项
# 如果你有RISC-V版本的FFmpeg，使用下面的路径
FFMPEG_INCLUDES = -I../libs_rv/ffmpeg/include
FFMPEG_LIBS = -L../libs_rv/ffmpeg/lib -lavcodec -lavformat -lavutil

BUILD_DIR = ./build

# Source directories
SRC_DIRS = ./project ./gui ./decoder
SOURCES = $(wildcard $(addsuffix /*.c,$(SRC_DIRS)))
OBJECTS = $(patsubst %.c,$(BUILD_DIR)/%.o,$(notdir $(SOURCES)))

# Include directories
INCLUDES = -I./project -I./gui -I./decoder $(FFMPEG_INCLUDES)

# 默认目标
all: $(BUILD_DIR)/$(TARGET)

# 创建构建目录
$(BUILD_DIR):
	mkdir -p $(BUILD_DIR)

# 编译目标文件
$(BUILD_DIR)/%.o: ./project/%.c | $(BUILD_DIR)
	$(CC) $(CFLAGS) $(INCLUDES) -c $< -o $@

$(BUILD_DIR)/%.o: ./gui/%.c | $(BUILD_DIR)
	$(CC) $(CFLAGS) $(INCLUDES) -c $< -o $@

$(BUILD_DIR)/%.o: ./decoder/%.c | $(BUILD_DIR)
	$(CC) $(CFLAGS) $(INCLUDES) -c $< -o $@

# 链接最终可执行文件
$(BUILD_DIR)/$(TARGET): $(OBJECTS) | $(BUILD_DIR)
	$(CC) $(CFLAGS) -o $@ $(OBJECTS) $(FFMPEG_LIBS)

# 清理构建文件
clean:
	rm -rf $(BUILD_DIR)

.PHONY: all clean
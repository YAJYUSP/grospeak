# 请在grospeak_lichee_rvnano目录下执行make

TARGET = main
CC = /home/yajyusp/桌面/grospeak/gcc/riscv64-linux-musl-x86_64/bin/riscv64-unknown-linux-musl-gcc
CFLAGS = -mcpu=c906fdv -march=rv64imafdcv0p7xthead -mcmodel=medany -mabi=lp64d -Wall

# FFmpeg配置选项（动态加载）
FFMPEG_INCLUDES = 
FFMPEG_LIBS = -ldl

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

# 链接最终可执行文件（带自动清理）
$(BUILD_DIR)/$(TARGET): $(OBJECTS) | $(BUILD_DIR)
	@echo "正在链接可执行文件..."
	@$(CC) $(CFLAGS) -o $@ $(OBJECTS) $(FFMPEG_LIBS) && \
		(echo "编译成功，清理中间文件..."; rm -f $(OBJECTS)) || \
		(echo "编译失败，清理中间文件..."; rm -f $(OBJECTS); exit 1)

# 清理构建文件
clean:
	rm -rf $(BUILD_DIR)

# 清理仅中间文件
clean-obj:
	rm -f $(OBJECTS)

.PHONY: all clean clean-obj
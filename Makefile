# 请在grospeak_lichee_rvnano目录下执行make

TARGET = main
CC = /home/yajyusp/桌面/grospeak/gcc/riscv64-linux-musl-x86_64/bin/riscv64-unknown-linux-musl-gcc
CFLAGS = -mcpu=c906fdv -march=rv64imafdcv0p7xthead -mcmodel=medany -mabi=lp64d -Wall

# Output directory
BUILD_DIR = ./build

# # 源文件根目录
# SRC_ROOT_DIRS = ./project \
# 				./gui/fb \
# 				./gui/lvgl/src \
# 				./gui/lvgl/examples/porting \
# 				./gui/lvgl/demos \
# 				./decoder
# # 头文件根目录
# INC_ROOT_DIRS = ./project \
# 				./gui/fb \
# 				./gui/lvgl/src \
# 				./gui/lvgl/examples/porting \
# 				./gui/lvgl/demos \
# 				./decoder
# # 递归搜索所有 .c 文件
# SOURCES = $(shell find $(SRC_ROOT_DIRS) -name "*.c")
# # 为每个源文件创建唯一的目标文件路径(保留目录结构避免重名)
# OBJECTS = $(patsubst ./%.c,$(BUILD_DIR)/%.o,$(SOURCES))
# # 递归搜索所有头文件目录
# INC_DIRS = $(shell find $(INC_ROOT_DIRS) -type d)
# INCLUDES = $(addprefix -I,$(INC_DIRS))

# 源文件搜索目录
SRC_DIRS =  ./project \
			./gui/lvgl/lvgl/src/core \
			./gui/lvgl/lvgl/src/draw \
			./gui/lvgl/lvgl/src/draw/sw \
			./gui/lvgl/lvgl/src/extra \
			./gui/lvgl/lvgl/src/extra/layouts/flex \
			./gui/lvgl/lvgl/src/extra/layouts/grid \
			./gui/lvgl/lvgl/src/extra/others/fragment \
			./gui/lvgl/lvgl/src/extra/others/gridnav \
			./gui/lvgl/lvgl/src/extra/others/imgfont \
			./gui/lvgl/lvgl/src/extra/others/msg \
			./gui/lvgl/lvgl/src/extra/others/ime \
			./gui/lvgl/lvgl/src/extra/others/monkey \
			./gui/lvgl/lvgl/src/extra/others/snapshot \
			./gui/lvgl/lvgl/src/extra/themes/basic \
			./gui/lvgl/lvgl/src/extra/themes/mono \
			./gui/lvgl/lvgl/src/extra/themes/default \
			./gui/lvgl/lvgl/src/extra/widgets/animimg \
			./gui/lvgl/lvgl/src/extra/widgets/calendar \
			./gui/lvgl/lvgl/src/extra/widgets/chart \
			./gui/lvgl/lvgl/src/extra/widgets/colorwheel \
			./gui/lvgl/lvgl/src/extra/widgets/imgbtn \
			./gui/lvgl/lvgl/src/extra/widgets/keyboard \
			./gui/lvgl/lvgl/src/extra/widgets/led \
			./gui/lvgl/lvgl/src/extra/widgets/list \
			./gui/lvgl/lvgl/src/extra/widgets/menu \
			./gui/lvgl/lvgl/src/extra/widgets/meter \
			./gui/lvgl/lvgl/src/extra/widgets/msgbox \
			./gui/lvgl/lvgl/src/extra/widgets/span \
			./gui/lvgl/lvgl/src/extra/widgets/spinbox \
			./gui/lvgl/lvgl/src/extra/widgets/spinner \
			./gui/lvgl/lvgl/src/extra/widgets/tabview \
			./gui/lvgl/lvgl/src/extra/widgets/tileview \
			./gui/lvgl/lvgl/src/extra/widgets/win \
			./gui/lvgl/lvgl/src/extra/libs/fsdrv \
			./gui/lvgl/lvgl/src/extra/libs/png \
			./gui/lvgl/lvgl/src/font \
			./gui/lvgl/lvgl/src/hal \
			./gui/lvgl/lvgl/src/misc \
			./gui/lvgl/lvgl/src/widgets \
			./gui/lvgl/lvgl/examples/porting \
			./gui/lvgl/lvgl/demos \
			./gui/lvgl/lvgl/demos/benchmark \
			./gui/lvgl/lvgl/demos/benchmark/assets \
			./gui/lvgl/lvgl/demos/stress \
			./gui/lvgl/lvgl/demos/music \
			./gui/lvgl/lvgl/demos/music/assets \
			./gui/lvgl/lv_drivers/display \
			./gui/lvgl/lv_drivers/indev \
           	./decoder

# 头文件包含目录(只需主要目录,代码中的头文件包含时用相对路径,比如 #include "demos/lv_demos.h")
INCLUDES = -I./project \
		   -I./gui/lvgl \
           -I./gui/lvgl/lvgl \
		   -I./gui/lvgl/lv_drivers \
           -I./decoder
		   
# 递归搜索所有 .c 文件
SOURCES = $(foreach dir,$(SRC_DIRS),$(wildcard $(dir)/*.c)) # 注意:wildcard只能遍历下一级目录
# 保留目录结构创建目标文件
OBJECTS = $(patsubst ./%.c,$(BUILD_DIR)/%.o,$(SOURCES))

# 默认目标
all: $(BUILD_DIR)/$(TARGET)

# 创建构建目录
$(BUILD_DIR):
	mkdir -p $(BUILD_DIR)

# 通用编译规则:匹配所有 .c 文件
$(BUILD_DIR)/%.o: ./%.c | $(BUILD_DIR)
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) $(INCLUDES) -c $< -o $@

DYNAMIC_LOAD_LIB = -ldl
# 链接最终可执行文件（带自动清理）
$(BUILD_DIR)/$(TARGET): $(OBJECTS) | $(BUILD_DIR)
	@echo "正在链接可执行文件..."
	@$(CC) $(CFLAGS) -o $@ $(OBJECTS) $(DYNAMIC_LOAD_LIB) && \
		(echo "编译成功，清理中间文件..."; rm -f $(OBJECTS)) || \
		(echo "编译失败，清理中间文件..."; rm -f $(OBJECTS); exit 1)

# 清理构建文件
clean:
	rm -rf $(BUILD_DIR)

# 清理仅中间文件
clean-obj:
	rm -f $(OBJECTS)

.PHONY: all clean clean-obj
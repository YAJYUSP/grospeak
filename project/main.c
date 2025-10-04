#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>
#include <unistd.h>
#include <libgen.h>
#include <fcntl.h>
#include <linux/fb.h>
#include <sys/ioctl.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <sys/select.h>
#include <time.h>
#include <signal.h>
#include <unistd.h>

#include "fbabgr8888.h"
#include "sipeed_logo.h"
#include "ffmpeg_dynamic.h"

// FFmpeg 解码器函数声明
int32_t open_input_output_files(const char* input_name, const char* output_name);
int32_t init_audio_decoder(const char* audio_codec);
int32_t audio_decoding();
void destroy_audio_decoder();
void close_input_output_files();

// 检查文件是否存在
int file_exists(const char *filename) {
    struct stat buffer;
    return (stat(filename, &buffer) == 0);
}

// 检查文件扩展名是否合法
int is_valid_extension(const char *filename) {
    const char *extension = strrchr(filename, '.');
    if (!extension) return 0;
    
    return (strcmp(extension, ".mp3") == 0 ||
            strcmp(extension, ".aac") == 0 ||
            strcmp(extension, ".flac") == 0 ||
            strcmp(extension, ".ogg") == 0);
}

// 获取文件名（不含扩展名）
char* get_filename_without_ext(const char *path) {
    char *str_copy = strdup(path);
    char *filename = basename(str_copy);
    char *filename_copy = strdup(filename);

    char *dot = strrchr(filename_copy, '.');
    if (dot) *dot = '\0';
    free(str_copy);
    return filename_copy;
}

int main(int argc, char *argv[])
{
    int verbose = 0;
    char *input_file = NULL;
    char *input_path = NULL;
    char output_file[512];
    char command[1024];

    /* 注册framebuffer设备*/
    int fbfd = -1;
    char *fbdev = "/dev/fb0";
    char *s;
    s = getenv("FRAMEBUFFER");
    if (s != NULL) {
        fbdev = s;
    }
    fbfd = open(fbdev, O_RDWR);
    if (fbfd < 0) {
        perror("can't open framebuffer device");
        exit(EXIT_FAILURE);
    }

    fbabgr8888 fb;
    
    /* 使用fb信息配置驱动*/
    if (ioctl(fbfd, FBIOGET_FSCREENINFO, &fb.fix_info) < 0) {
        perror("can't get framebuffer fix info");
        exit(EXIT_FAILURE);
    }
    if (ioctl(fbfd, FBIOGET_VSCREENINFO, &fb.var_info) < 0) {
        perror("can't get framebuffer var info");
        exit(EXIT_FAILURE);
    }
    
    fb.mem = mmap(NULL, fb.fix_info.smem_len, PROT_READ | PROT_WRITE,
            MAP_SHARED, fbfd, 0);
    if (fb.mem == MAP_FAILED) {
        perror("mmap");
        exit(EXIT_FAILURE);
    }

    int i = 0;  // 初始化变量
    uint32_t *src, *dst;
    src = (uint32_t *)&logo_256x33_abgr8888[0];
    dst = (uint32_t *)fb.mem;
    
    // for (int row = 0; row < 854; row++) {
    //     memset(dst, 0xffffffff, 480 * sizeof(uint32_t)); //abgr8888
    //     dst += (fb.fix_info.line_length / sizeof(uint32_t));  // 移动到framebuffer下一行
    // }
    fbabgr8888_draw_solid(&fb,
        0,
        0,
        fb.var_info.xres,
        fb.var_info.yres,
        ABGR8888_YELLO | ABGR8888_ALPHA);

    int x, y;
    int patsize;
    patsize = fb.var_info.xres >> 3;
    x = patsize;
    y = fb.var_info.yres - patsize;
    fbabgr8888_draw_solid(&fb,
        x - patsize,
        y - patsize,
        x,
        y,
        ABGR8888_RED | ABGR8888_ALPHA);
    fbabgr8888_draw_str(&fb,
            x - patsize,
            y - patsize,
            ABGR8888_BLACK | ABGR8888_ALPHA,
            ABGR8888_WHITE | ABGR8888_ALPHA,
            " RED ");

    fbabgr8888_draw_solid(&fb,
            x,
            y - patsize,
            x + patsize,
            y,
            ABGR8888_GREEN | ABGR8888_ALPHA);
    fbabgr8888_draw_str(&fb,
            x,
            y - patsize,
            ABGR8888_BLACK | ABGR8888_ALPHA,
            ABGR8888_WHITE | ABGR8888_ALPHA,
            " GREEN ");


    fbabgr8888_draw_solid(&fb,
            x - patsize,
            y,
            x,
            y + patsize,
            ABGR8888_BLUE | ABGR8888_ALPHA);
    fbabgr8888_draw_str(&fb,
            x - patsize,
            y,
            ABGR8888_BLACK | ABGR8888_ALPHA,
            ABGR8888_WHITE | ABGR8888_ALPHA,
            " BLUE ");

    fbabgr8888_draw_solid(&fb,
            x,
            y,
            x + patsize,
            y + patsize,
            ABGR8888_WHITE | ABGR8888_ALPHA);
    fbabgr8888_draw_str(&fb,
            x,
            y,
            ABGR8888_BLACK | ABGR8888_ALPHA,
            ABGR8888_WHITE | ABGR8888_ALPHA,
            " WHITE ");

    x = fb.var_info.xres - patsize; 
    y = fb.var_info.yres - patsize;

    int xmin, ymin, xmax, ymax;
    uint32_t color;

    xmin = x - patsize;
    ymin = y - patsize;
    xmax = x;
    ymax = y;

    for (; xmin < xmax; xmin++) {
    if (xmin & 1) {
    color = ABGR8888_BLACK | ABGR8888_ALPHA;
    } else {
    color = ABGR8888_WHITE | ABGR8888_ALPHA;
    }
    fbabgr8888_draw_yline(&fb, ymin, ymax, xmin, color);
    }
    fbabgr8888_draw_str(&fb,
            x - patsize,
            y - patsize,
            ABGR8888_BLACK | ABGR8888_ALPHA,
            ABGR8888_WHITE | ABGR8888_ALPHA,
            " VLINE ");

    xmin = x;
    ymin = y - patsize;
    xmax = x + patsize;
    ymax = y;

    for (; ymin < ymax; ymin++) {
    if (ymin & 1) {
    color = ABGR8888_BLACK | ABGR8888_ALPHA;
    } else {
    color = ABGR8888_WHITE | ABGR8888_ALPHA;
    }
    fbabgr8888_draw_xline(&fb, xmin, xmax, ymin, color);
    }
    fbabgr8888_draw_str(&fb,
            x,
            y - patsize,
            ABGR8888_BLACK | ABGR8888_ALPHA,
            ABGR8888_WHITE | ABGR8888_ALPHA,
            " HLINE ");


    xmin = x - patsize;
    ymin = y;
    xmax = x;
    ymax = y + patsize;

    for (; ymin < ymax; ymin++) {
    for (xmin = x - patsize; xmin < xmax; xmin++) {
    if ((xmin + ymin) & 1) {
    color = ABGR8888_BLACK | ABGR8888_ALPHA;
    } else {
    color = ABGR8888_WHITE | ABGR8888_ALPHA;
    }
    fbabgr8888_draw_pixel(&fb, xmin, ymin, color);
    }
    }

    fbabgr8888_draw_str(&fb,
            x - patsize,
            y,
            ABGR8888_BLACK | ABGR8888_ALPHA,
            ABGR8888_WHITE | ABGR8888_ALPHA,
            " CHESS ");

    fbabgr8888_draw_solid(&fb,
            x,
            y,
            x + patsize,
            y + patsize,
            ABGR8888_BLACK | ABGR8888_ALPHA);
    fbabgr8888_draw_str(&fb,
            x,
            y,
            ABGR8888_BLACK | ABGR8888_ALPHA,
            ABGR8888_WHITE | ABGR8888_ALPHA,
            " BLACK ");

    dst = (uint32_t *)fb.mem;
    // 正确的图像复制：256x33的图像
    for (int row = 0; row < 33; row++) {
        memcpy(dst, src, 256 * sizeof(uint32_t));  // 复制一行256个像素
        src += 256;  // 移动到下一行
        dst += (fb.fix_info.line_length / sizeof(uint32_t));  // 移动到framebuffer下一行
    }


    // 解析命令行参数（支持 -v/--verbose、-i/--input）
    for (i = 1; i < argc; i++) {
        if (strcmp(argv[i], "-v") == 0 || strcmp(argv[i], "--verbose") == 0) {
            verbose = 1;
        } else if (strcmp(argv[i], "-i") == 0 && i + 1 < argc) {
            input_file = argv[++i];
        } else if (strncmp(argv[i], "--input=", 8) == 0) {
            input_file = argv[i] + 8;
        }
    }
    
    // 检查是否提供了输入文件
    if (input_file == NULL) {
        fprintf(stderr, "错误: 请提供音频文件路径或文件名\n");
        fprintf(stderr, "用法: %s [-v|--verbose] [-i 路径/文件或--input=路径/文件]\n", argv[0]);
        fprintf(stderr, "支持的格式: .mp3, .aac\n");
        return 1;
    }

    // 规范化为绝对路径（若失败则原样使用）
    input_path = realpath(input_file, NULL);
    if (input_path == NULL) {
        input_path = strdup(input_file);
    }

    // 检查文件是否存在
    if (!file_exists(input_path)) {
        fprintf(stderr, "错误: 文件 '%s' 不存在\n", input_path);
        free(input_path);
        return 1;
    }

    // 检查文件扩展名是否合法
    if (!is_valid_extension(input_path)) {
        fprintf(stderr, "错误: 不支持的文件格式，仅支持 .mp3, .aac, .flac, .ogg\n");
        free(input_path);
        return 1;
    }
 
    // 生成输出文件名
    char *filename = get_filename_without_ext(input_path);
    snprintf(output_file, sizeof(output_file), "%s.wav", filename);
    fprintf(stderr, "output_file = '%s'\n", output_file);
    // free(filename);
    
    // 尝试使用动态加载的 FFmpeg 库进行解码
    printf("动态加载 FFmpeg 库...\n");
    if (load_ffmpeg_libraries() == 0) {  
        printf("正在将 '%s' 转换为 '%s'...\n", input_path, output_file);
        
        // 打开输入输出文件
        if (open_input_output_files(input_path, output_file) != 0) {
            fprintf(stderr, "无法打开输入或输出文件\n");
            unload_ffmpeg_libraries();
            free(input_path);
            return 1;
        }
        
        // 确定音频格式
        const char *extension = strrchr(input_path, '.');
        const char *codec_name = "MP3";  // 默认
        if (extension) {
            if (strcmp(extension, ".aac") == 0) {
                codec_name = "AAC";
            } else if (strcmp(extension, ".mp3") == 0) {
                codec_name = "MP3";
            }
        }
        
        // 初始化解码器
        if (init_audio_decoder(codec_name) != 0) {
            close_input_output_files();
            unload_ffmpeg_libraries();
            free(input_path);
            return 1;
        }
        
        // 执行解码
        int result = audio_decoding();
        
        // 清理资源
        destroy_audio_decoder();
        close_input_output_files();
        unload_ffmpeg_libraries();
        
        if (result == 0) {
            printf("转换成功: '%s' 已保存\n", output_file);
        } else {
            fprintf(stderr, "音频解码失败\n");
        }
        
        free(input_path);
        return result;
    } else {
        printf("无法加载 FFmpeg 库，使用系统命令...\n");
        
        // 构建ffmpeg命令
        if (verbose) {
            snprintf(command, sizeof(command), "ffmpeg -i \"%s\" -v verbose -ar 48000 -ac 1 \"%s\"", input_path, output_file);
            printf("执行命令: %s\n", command);
        } else {
            snprintf(command, sizeof(command), "ffmpeg -i \"%s\" -v error -ar 48000 -ac 1 \"%s\"", input_path, output_file);
        }
        
        // 执行命令
        printf("正在将 '%s' 转换为 '%s'...\n", input_path, output_file);
        
        int result = system(command);
        
        if (result == 0) {
            printf("转换成功: '%s' 已保存\n", output_file);
            free(input_path);
            return 0;
        } else {
            fprintf(stderr, "转换失败，ffmpeg返回错误码: %d\n", result);
            free(input_path);
            return 1;
        }
    }
}

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <libgen.h>
#include <sys/stat.h>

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
    int i;
    
    // 解析命令行参数（支持 -v/--verbose、-i/--input，或位置参数）
    for (i = 1; i < argc; i++) {
        if (strcmp(argv[i], "-v") == 0 || strcmp(argv[i], "--verbose") == 0) {
            verbose = 1;
        } else if (strcmp(argv[i], "-i") == 0 && i + 1 < argc) {
            input_file = argv[++i];
        } else if (strncmp(argv[i], "--input=", 8) == 0) {
            input_file = argv[i] + 8;
        } else if (argv[i][0] != '-' && input_file == NULL) {
            // 第一个非选项参数作为输入文件
            input_file = argv[i];
        }
    }
    
    // 检查是否提供了输入文件
    if (input_file == NULL) {
        fprintf(stderr, "错误: 请提供音频文件路径或文件名\n");
        fprintf(stderr, "用法: %s [-v|--verbose] [-i 路径/文件或--input=路径/文件] [位置参数输入文件]\n", argv[0]);
        fprintf(stderr, "支持的格式: .mp3, .aac, .flac, .ogg\n");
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

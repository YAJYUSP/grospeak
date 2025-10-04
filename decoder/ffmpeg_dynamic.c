#include "ffmpeg_dynamic.h"
#include <stdio.h>
#include <dlfcn.h>

// 库句柄
void *libavcodec_handle = NULL;
void *libavutil_handle = NULL;

// 函数指针变量
avcodec_find_decoder_func avcodec_find_decoder_ptr = NULL;
av_parser_init_func av_parser_init_ptr = NULL;
av_parser_close_func av_parser_close_ptr = NULL;
avcodec_alloc_context3_func avcodec_alloc_context3_ptr = NULL;
avcodec_open2_func avcodec_open2_ptr = NULL;
avcodec_free_context_func avcodec_free_context_ptr = NULL;
av_frame_alloc_func av_frame_alloc_ptr = NULL;
av_frame_free_func av_frame_free_ptr = NULL;
av_packet_alloc_func av_packet_alloc_ptr = NULL;
av_packet_free_func av_packet_free_ptr = NULL;
av_parser_parse2_func av_parser_parse2_ptr = NULL;
avcodec_send_packet_func avcodec_send_packet_ptr = NULL;
avcodec_receive_frame_func avcodec_receive_frame_ptr = NULL;
av_get_bytes_per_sample_func av_get_bytes_per_sample_ptr = NULL;

// 加载单个函数的宏
#define LOAD_SYMBOL(handle, symbol) \
    do { \
        symbol##_ptr = (symbol##_func)dlsym(handle, #symbol); \
        if (!symbol##_ptr) { \
            fprintf(stderr, "无法加载符号 %s: %s\n", #symbol, dlerror()); \
            return -1; \
        } \
    } while(0)

int load_ffmpeg_libraries(void) {
    // 清理之前的加载
    unload_ffmpeg_libraries();
    // 加载 libavcodec
    libavcodec_handle = dlopen(TARGET_DL_PATH"libavcodec.so", RTLD_LAZY);
    if (!libavcodec_handle) {
        fprintf(stderr, "无法加载 libavcodec: %s\n", dlerror());
        return -1;
    }
    // 加载 libavutil
    libavutil_handle = dlopen(TARGET_DL_PATH"libavutil.so", RTLD_LAZY);
    if (!libavutil_handle) {
        fprintf(stderr, "无法加载 libavutil: %s\n", dlerror());
        unload_ffmpeg_libraries();
        return -1;
    }
    printf("成功加载 FFmpeg 动态库\n");
    
    // 加载所有需要的函数
    LOAD_SYMBOL(libavcodec_handle, avcodec_find_decoder);
    LOAD_SYMBOL(libavcodec_handle, av_parser_init);
    LOAD_SYMBOL(libavcodec_handle, av_parser_close);
    LOAD_SYMBOL(libavcodec_handle, avcodec_alloc_context3);
    LOAD_SYMBOL(libavcodec_handle, avcodec_open2);
    LOAD_SYMBOL(libavcodec_handle, avcodec_free_context);
    LOAD_SYMBOL(libavcodec_handle, av_packet_alloc);
    LOAD_SYMBOL(libavcodec_handle, av_packet_free);
    LOAD_SYMBOL(libavcodec_handle, av_parser_parse2);
    LOAD_SYMBOL(libavcodec_handle, avcodec_send_packet);
    LOAD_SYMBOL(libavcodec_handle, avcodec_receive_frame);
    
    LOAD_SYMBOL(libavutil_handle, av_frame_alloc);
    LOAD_SYMBOL(libavutil_handle, av_frame_free);
    LOAD_SYMBOL(libavutil_handle, av_get_bytes_per_sample);
    
    printf("成功加载所有 FFmpeg 函数符号\n");
    return 0;
}

void unload_ffmpeg_libraries(void) {
    if (libavcodec_handle) {
        dlclose(libavcodec_handle);
        libavcodec_handle = NULL;
    }
    
    if (libavutil_handle) {
        dlclose(libavutil_handle);
        libavutil_handle = NULL;
    }
    
    // 清空所有函数指针
    avcodec_find_decoder_ptr = NULL;
    av_parser_init_ptr = NULL;
    av_parser_close_ptr = NULL;
    avcodec_alloc_context3_ptr = NULL;
    avcodec_open2_ptr = NULL;
    avcodec_free_context_ptr = NULL;
    av_frame_alloc_ptr = NULL;
    av_frame_free_ptr = NULL;
    av_packet_alloc_ptr = NULL;
    av_packet_free_ptr = NULL;
    av_parser_parse2_ptr = NULL;
    avcodec_send_packet_ptr = NULL;
    avcodec_receive_frame_ptr = NULL;
    av_get_bytes_per_sample_ptr = NULL;
}

int ffmpeg_is_loaded(void) {
    return (libavcodec_handle != NULL && libavutil_handle != NULL &&
            avcodec_find_decoder_ptr != NULL && av_frame_alloc_ptr != NULL);
}

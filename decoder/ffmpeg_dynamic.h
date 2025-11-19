#ifndef FFMPEG_DYNAMIC_H
#define FFMPEG_DYNAMIC_H

#include <dlfcn.h>
#include <stdio.h> 
#include <stdint.h>

#include <libavcodec/avcodec.h>
#include <libavutil/avutil.h>

#define TARGET_DL_PATH "/usr/lib/"

// // FFmpeg 结构体
// typedef struct AVCodec AVCodec;
// typedef struct AVCodecContext AVCodecContext;
// typedef struct AVFrame AVFrame;
// typedef struct AVPacket AVPacket;
// typedef struct AVCodecParserContext AVCodecParserContext;

// // FFmpeg supported codec id(suffix)
// typedef enum AVCodecID {
//     AV_CODEC_ID_NONE,
//     AV_CODEC_ID_MP3 = 0x15001,
//     AV_CODEC_ID_AAC = 0x15002,
// } AVCodecID;

// // FFmpeg supported sample format(bytes per sample)
// typedef enum AVSampleFormat {
//     AV_SAMPLE_FMT_NONE = -1,
//     AV_SAMPLE_FMT_U8,
//     AV_SAMPLE_FMT_S16,
//     AV_SAMPLE_FMT_S32,
//     AV_SAMPLE_FMT_FLT,
//     AV_SAMPLE_FMT_DBL,
//     AV_SAMPLE_FMT_U8P,
//     AV_SAMPLE_FMT_S16P,
//     AV_SAMPLE_FMT_S32P,
//     AV_SAMPLE_FMT_FLTP,
//     AV_SAMPLE_FMT_DBLP,
// } AVSampleFormat;

// // 错误码定义
// #define AVERROR(e) (-(e))
// #define EAGAIN       11
// #define AVERROR_EOF  AVERROR(5)

// // 常量定义
// #define AV_NOPTS_VALUE          ((int64_t)0x8000000000000000LL)
// #define AV_INPUT_BUFFER_PADDING_SIZE 64

// 动态加载的库句柄
extern void *libavcodec_handle;
extern void *libavutil_handle;

// FFmpeg 函数指针类型定义
typedef const AVCodec* (*avcodec_find_decoder_func)(enum AVCodecID id);
typedef AVCodecParserContext* (*av_parser_init_func)(int codec_id);
typedef void (*av_parser_close_func)(AVCodecParserContext *s);
typedef AVCodecContext* (*avcodec_alloc_context3_func)(const AVCodec *codec);
typedef int (*avcodec_open2_func)(AVCodecContext *avctx, const AVCodec *codec, void **options);
typedef void (*avcodec_free_context_func)(AVCodecContext **avctx);
typedef AVFrame* (*av_frame_alloc_func)(void);
typedef void (*av_frame_free_func)(AVFrame **frame);
typedef AVPacket* (*av_packet_alloc_func)(void);
typedef void (*av_packet_free_func)(AVPacket **pkt);
typedef int (*av_parser_parse2_func)(AVCodecParserContext *s,
                                     AVCodecContext *avctx,
                                     uint8_t **poutbuf, int *poutbuf_size,
                                     const uint8_t *buf, int buf_size,
                                     int64_t pts, int64_t dts,
                                     int64_t pos);
typedef int (*avcodec_send_packet_func)(AVCodecContext *avctx, const AVPacket *avpkt);
typedef int (*avcodec_receive_frame_func)(AVCodecContext *avctx, AVFrame *frame);
typedef int (*av_get_bytes_per_sample_func)(enum AVSampleFormat sample_fmt);

// 全局函数指针
extern avcodec_find_decoder_func avcodec_find_decoder_ptr;
extern av_parser_init_func av_parser_init_ptr;
extern av_parser_close_func av_parser_close_ptr;
extern avcodec_alloc_context3_func avcodec_alloc_context3_ptr;
extern avcodec_open2_func avcodec_open2_ptr;
extern avcodec_free_context_func avcodec_free_context_ptr;
extern av_frame_alloc_func av_frame_alloc_ptr;
extern av_frame_free_func av_frame_free_ptr;
extern av_packet_alloc_func av_packet_alloc_ptr;
extern av_packet_free_func av_packet_free_ptr;
extern av_parser_parse2_func av_parser_parse2_ptr;
extern avcodec_send_packet_func avcodec_send_packet_ptr;
extern avcodec_receive_frame_func avcodec_receive_frame_ptr;
extern av_get_bytes_per_sample_func av_get_bytes_per_sample_ptr;

// // 基本结构体定义（简化版本）
// struct AVFrame {
//     uint8_t *data[8];
//     int linesize[8];
//     int nb_samples;
//     int channels;
//     enum AVSampleFormat format;
//     // 其他字段根据需要添加
// };

// struct AVPacket {
//     uint8_t *data;
//     int size;
//     // 其他字段根据需要添加
// };

// struct AVCodecContext {
//     enum AVSampleFormat sample_fmt;
//     int channels;
//     int sample_rate;
//     // 其他字段根据需要添加
// };

// struct AVCodec {
//     enum AVCodecID id;  
//     // 其他字段根据需要添加
// };

// // 函数声明
// int load_ffmpeg_libraries(void);
// void unload_ffmpeg_libraries(void);
// int ffmpeg_is_loaded(void);

// 宏定义用于简化函数调用
#define avcodec_find_decoder(id) avcodec_find_decoder_ptr(id)
#define av_parser_init(id) av_parser_init_ptr(id)
#define av_parser_close(s) av_parser_close_ptr(s)
#define avcodec_alloc_context3(codec) avcodec_alloc_context3_ptr(codec)
#define avcodec_open2(avctx, codec, options) avcodec_open2_ptr(avctx, codec, options)
#define avcodec_free_context(avctx) avcodec_free_context_ptr(avctx)
#define av_frame_alloc() av_frame_alloc_ptr()
#define av_frame_free(frame) av_frame_free_ptr(frame)
#define av_packet_alloc() av_packet_alloc_ptr()
#define av_packet_free(pkt) av_packet_free_ptr(pkt)
#define av_parser_parse2(s, avctx, poutbuf, poutbuf_size, buf, buf_size, pts, dts, pos) \
    av_parser_parse2_ptr(s, avctx, poutbuf, poutbuf_size, buf, buf_size, pts, dts, pos)
#define avcodec_send_packet(avctx, avpkt) avcodec_send_packet_ptr(avctx, avpkt)
#define avcodec_receive_frame(avctx, frame) avcodec_receive_frame_ptr(avctx, frame)
#define av_get_bytes_per_sample(fmt) av_get_bytes_per_sample_ptr(fmt)

#endif // FFMPEG_DYNAMIC_H

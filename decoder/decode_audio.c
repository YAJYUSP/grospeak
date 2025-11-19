#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <strings.h>
#include "ffmpeg_dynamic.h"

// 函数声明
int32_t write_samples_to_pcm(AVFrame* frame, AVCodecContext* codec_ctx);
int32_t write_wav_header(FILE* file, int sample_rate, int channels, int bits_per_sample);
int32_t update_wav_header(FILE* file, int data_size);


#define AUDIO_INBUF_SIZE 20480
#define AUDIO_REFILL_THRESH 4096
static FILE* input_file = NULL;
static FILE* output_file = NULL;
static const AVCodec* codec = NULL;
static AVCodecContext* codec_ctx = NULL; // data context used by audio codec
static AVPacket* pkt = NULL; // audio packet
static AVFrame* frame = NULL;
static AVCodecParserContext* parser = NULL; // audio codec parser
static enum AVCodecID audio_codec_id;
static int total_data_size = 0;  // 记录写入的PCM数据总大小

void close_input_output_files(){
    if(input_file != NULL){
        fclose(input_file);
        input_file = NULL;
    }
    if(output_file != NULL){
        fclose(output_file);
        output_file = NULL;
    }
}

int32_t open_input_output_files(const char* input_name, const char* output_name){
    if(strlen(input_name) == 0 || strlen(output_name) == 0){
        printf("Error: empty input or output file name.\n");
        return -1;
    }
    close_input_output_files();
    input_file = fopen(input_name, "rb"); // rb：读取一个二进制文件，该文件必须存在
    if(input_file == NULL){
        printf("Error: failed to open input file.\n");
        return -1;
    }
    output_file = fopen(output_name, "wb"); // wb:打开或新建一个二进制文件，只允许写
    if(output_file == NULL){
        printf("Error: failed to open output file.\n");
        return -1;
    }
    uint8_t ID3V2_Header[10];
    fread(ID3V2_Header, 10, 1, input_file);
    long ID3V2_Size = ((ID3V2_Header[6] & 0x7f) << 21) + ((ID3V2_Header[7] & 0x7f) << 14) + ((ID3V2_Header[8] & 0x7f) << 7) + (ID3V2_Header[9] & 0x7f) + 10;
    fseek(input_file, ID3V2_Size, SEEK_SET);
    return 0;
}

int32_t init_audio_decoder(const char* audio_codec){
    // 检查 FFmpeg 库是否已加载
    if (!ffmpeg_is_loaded()) {
        printf("Error: FFmpeg libraries not loaded\n");
        return -1;
    }
    
    if(strcasecmp(audio_codec, "MP3") == 0){
        audio_codec_id = AV_CODEC_ID_MP3;
        printf("Select codec id: MP3\n");
    }
    else if(strcasecmp(audio_codec, "AAC") == 0){
        audio_codec_id = AV_CODEC_ID_AAC;
        printf("Select codec id: AAC\n");
    }
    else{
        printf("Error: audio format not supported.\n");
        return -1;
    }
    
    codec = avcodec_find_decoder(audio_codec_id);
    if(!codec){
        printf("Error: could not find decoder.\n");
        return -1;
    }

    printf("Debug: codec found, codec->id = %d (0x%x)\n", codec->id, codec->id);
    printf("Debug: trying to init parser with id = %d\n", codec->id);
    
    parser = av_parser_init(codec->id);
    if(!parser){
        printf("Error: could not init parser.\n");
        return -1;
    }
    
    codec_ctx = avcodec_alloc_context3(codec);
    if(!codec_ctx){
        printf("Error: could not alloc codec_ctx.\n");
        return -1;
    }
    
    int32_t result = avcodec_open2(codec_ctx, codec, NULL);
    if(result < 0){
        printf("Error: could not open codec.\n");
        return -1;
    }
    
    frame = av_frame_alloc();
    if(!frame){
        printf("Error: could not alloc frame.\n");
        return -1;
    }
    
    pkt = av_packet_alloc();
    if(!pkt){
        printf("Error: could not alloc packet.\n");
        return -1;
    }
    
    // 写入WAV文件头 (使用默认参数，稍后会根据实际音频参数更新)
    // 注意：这里先写入一个临时头，实际参数会在第一个frame解码后获得
    write_wav_header(output_file, 44100, 2, 16);  // 默认参数
    printf("WAV header written (will be updated after decoding)\n");
    
    return 0;
}
void destroy_audio_decoder(){
    if (parser) {
        av_parser_close(parser);
        parser = NULL;
    }
    if (codec_ctx) {
        avcodec_free_context(&codec_ctx);
    }
    if (frame) {
        av_frame_free(&frame);
    }
    if (pkt) {
        av_packet_free(&pkt);
    }
    
    // 如果有输出文件，更新WAV头
    if (output_file && total_data_size > 0) {
        update_wav_header(output_file, total_data_size);
        printf("WAV header updated with %d bytes of PCM data\n", total_data_size);
    }
    
    // 重置计数器
    total_data_size = 0;
}

int32_t read_data_to_buf(uint8_t* buf, int32_t size, int32_t* out_size){
    int32_t read_size = fread(buf, 1, size, input_file);
    if(read_size == 0){
        return -1;
    }
    *out_size = read_size;
    return 0;
}

int32_t end_of_input_file(){
    return feof(input_file);
}
static int32_t decode_packet(int flushing){
    static int first_frame = 1;  // 标记是否是第一帧
    int32_t result = 0;
    result = avcodec_send_packet(codec_ctx, flushing ? NULL : pkt); // send audio packet to codec context
    if(result < 0){
        printf("Error: send audio packet to codec context failed, result: %d\n", result);
        return -1;
    }   
    while(result >= 0){
        result = avcodec_receive_frame(codec_ctx, frame); // get available decoded frame from library until
        if(result == AVERROR(EAGAIN) || result == AVERROR_EOF){
            return 1;
        }
        else if(result < 0){
            printf("Error: avcodec_receive_frame failed.\n");
            return -1;
        }
        
        // 如果是第一帧，用实际参数重新写入WAV头
        if (first_frame) {
            first_frame = 0;
            fseek(output_file, 0, SEEK_SET);  // 回到文件开头
            int bits_per_sample = av_get_bytes_per_sample(codec_ctx->sample_fmt) * 8;
            write_wav_header(output_file, codec_ctx->sample_rate, codec_ctx->channels, bits_per_sample);
            printf("WAV header updated with actual parameters: %d Hz, %d channels, %d bits\n", 
                   codec_ctx->sample_rate, codec_ctx->channels, bits_per_sample);
        }
        
        if(flushing){
            printf("flushing: ");
        }
        write_samples_to_pcm(frame, codec_ctx); // write decoded frame to pcm file
        /*  frame->nb_samples: samples per frame 
            frame->channels: channels per sample */
        printf("frame->nb_samples: %d, frame->channels: %d\n", frame->nb_samples, frame->channels); 
    } 
    return 0;
}
int32_t audio_decoding(){
    uint8_t inbuf[AUDIO_INBUF_SIZE + AV_INPUT_BUFFER_PADDING_SIZE] = {0};
    int32_t result = 0;
    uint8_t* data = NULL;
    int32_t data_size = 0;
    
    while(!end_of_input_file()){
        result = read_data_to_buf(inbuf, AUDIO_INBUF_SIZE, &data_size); // read AUDIO_INBUF_SIZE data from mp3 file to inbuf
        if(result < 0){
            printf("Error: read_data_to_buf failed.\n");
            return -1;
        }
        data = inbuf;
        while(data_size > 0){ // parsing inbuf raw data to audio packet, until inbuf data is parsed completely
            result = av_parser_parse2(parser, codec_ctx, &pkt->data, &pkt->size, data, data_size, AV_NOPTS_VALUE, AV_NOPTS_VALUE, 0);
            if(result < 0){
                printf("Error: av_parser_parse2 failed.\n");
                return -1;
            }
            data += result; // update data pointer
            data_size -= result; // update data size
            if(pkt->size){ // finish parsing all inbuf data
                printf("Parsed packet size: %d\n", pkt->size);
                decode_packet(0); // decode audio packet and write to wav file
            }
            /* if the remaining unparsed data is less than AUDIO_REFILL_THRESH,
               move the remaining data to the beginning of inbuf and read more data from mp3 file until inbuf is full
            */
            if (data_size < AUDIO_REFILL_THRESH) { 
                memmove(inbuf, data, data_size);
                data = inbuf;
                int len = fread(data + data_size, 1, AUDIO_INBUF_SIZE - data_size, input_file);
                if (len > 0)
                    data_size += len;
            }
        }   
    }               
    decode_packet(1);
    return 0;
}       

int32_t write_samples_to_pcm(AVFrame* frame, AVCodecContext* codec_ctx){
    int data_size = av_get_bytes_per_sample(codec_ctx->sample_fmt); // get bps of the codec context
    if(data_size < 0){
        printf("Error: codec_ctx->sample_fmt invalid.\n");
        return -1;
    }
    
    int frame_data_size = 0;
    /* frame{
        ...
        sample0{
            data[left]{
            }
            data[right]{
            }
        }

        sample1{
            data[left]{
            }
            data[right]{
            }
        }
        ...
    }
    */
    for(int i = 0; i < frame->nb_samples; i++){ // write a frame to wav file
        for(int ch = 0; ch < codec_ctx->channels; ch++){
            fwrite(frame->data[ch] + i * data_size, 1, data_size, output_file);
            frame_data_size += data_size;
        }
    }
    total_data_size += frame_data_size;  // 累计PCM数据大小
    return 0;
}

// 写入WAV文件头
int32_t write_wav_header(FILE* file, int sample_rate, int channels, int bits_per_sample) {
    // WAV文件头结构
    uint8_t header[44] = {
        // RIFF chunk descriptor
        'R', 'I', 'F', 'F',  // ChunkID
        0, 0, 0, 0,          // ChunkSize (将在后面更新)
        'W', 'A', 'V', 'E',  // Format
        
        // fmt sub-chunk
        'f', 'm', 't', ' ',  // Subchunk1ID
        16, 0, 0, 0,         // Subchunk1Size (16 for PCM)
        1, 0,                // AudioFormat (1 for PCM)
        0, 0,                // NumChannels (将设置)
        0, 0, 0, 0,          // SampleRate (将设置)
        0, 0, 0, 0,          // ByteRate (将设置)
        0, 0,                // BlockAlign (将设置)
        0, 0,                // BitsPerSample (将设置)
        
        // data sub-chunk
        'd', 'a', 't', 'a',  // Subchunk2ID
        0, 0, 0, 0           // Subchunk2Size (将在后面更新)
    };
    
    // 设置声道数
    header[22] = channels & 0xFF;
    header[23] = (channels >> 8) & 0xFF;
    
    // 设置采样率
    header[24] = sample_rate & 0xFF;
    header[25] = (sample_rate >> 8) & 0xFF;
    header[26] = (sample_rate >> 16) & 0xFF;
    header[27] = (sample_rate >> 24) & 0xFF;
    
    // 设置字节率 (SampleRate * NumChannels * BitsPerSample/8)
    int byte_rate = sample_rate * channels * bits_per_sample / 8;
    header[28] = byte_rate & 0xFF;
    header[29] = (byte_rate >> 8) & 0xFF;
    header[30] = (byte_rate >> 16) & 0xFF;
    header[31] = (byte_rate >> 24) & 0xFF;
    
    // 设置块对齐 (NumChannels * BitsPerSample/8)
    int block_align = channels * bits_per_sample / 8;
    header[32] = block_align & 0xFF;
    header[33] = (block_align >> 8) & 0xFF;
    
    // 设置位深度
    header[34] = bits_per_sample & 0xFF;
    header[35] = (bits_per_sample >> 8) & 0xFF;
    
    // 写入头部
    fwrite(header, 1, 44, file);
    return 0;
}

// 更新WAV文件头中的数据大小
int32_t update_wav_header(FILE* file, int data_size) {
    // 计算总文件大小
    int file_size = 36 + data_size;
    
    // 更新ChunkSize (文件大小-8)
    fseek(file, 4, SEEK_SET);
    fwrite(&file_size, 4, 1, file);
    
    // 更新Subchunk2Size (PCM数据大小)
    fseek(file, 40, SEEK_SET);
    fwrite(&data_size, 4, 1, file);
    
    return 0;
}


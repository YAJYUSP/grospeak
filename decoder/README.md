# 1.加载ffmpeg库
- 调用load_ffmpeg_libraries():
    - 使用dlopen()加载需要的ffmpeg库,之后加载所有需要的库函数

# 初始化编解码器
- open_input_output_files():
    - OS打开指定的输入以及输出文件,方便后续使用
- 分析输入文件的格式,指定codec_name
- init_audio_decoder():
    - 检查FFmpeg库是否已加载
    - 检查是否支持指定codec_name的decoder
    - 初始化parser
    - 分配context
    - 打开decoder并指定给context
    - 分配frame
    - 分配packet
# 开始解码
- audio_decoding():
    - 从input文件读取AUDIO_INBUF_SIZE的raw数据存入inbuf
    - av_parser_parse2():
        - 把inbuf中的raw数据parse成packet,并把属性信息填进context
    - 如果packet非空,执行decode_packet():
        - 使用avcodec_send_packet()来把packet内容送进decoder
        - 如果decoder成功处理,则使用avcodec_receive_frame()接收解码后的frame数据
        - write_samples_to_pcm():
            - 从context获取frame数据的采样数与通道数,全部写入output文件中.frame结构如下
            '''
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
    '''
    - 重复上述操作直到输入文件EOF
        
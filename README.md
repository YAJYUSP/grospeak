# 项目记录

为避免交叉编译环境冲突(RISC-V编译器使用x86_64的头文件),不引用交叉编译系统头文件路径`-I/usr/include/x86_64-linux-gnu`,而单独把ffmpeg的header复制进本工程(decoder/下)
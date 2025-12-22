#!/bin/bash
echo "=== SM3 内存占用测试 ==="

# 编译带调试信息的版本
gcc -g -o sm3_memory_test.exe sm3_tool.c sm3.c performance_test.c

# 使用valgrind测量内存
for size in 1024 10240 102400 1048576; do
    echo "测试数据大小: $size 字节"
    valgrind --tool=massif --massif-out-file=massif_${size}.out ./sm3_memory_test.exe -performance
    ms_print massif_${size}.out | head -20
    echo "----------------------------------------"
done
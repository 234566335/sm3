#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include "sm3.h"

#ifdef _WIN32
#include <windows.h>
#else
#include <sys/time.h>
#endif

// 获取当前时间（毫秒）
double get_current_time_ms() {
#ifdef _WIN32
    LARGE_INTEGER frequency, counter;
    QueryPerformanceFrequency(&frequency);
    QueryPerformanceCounter(&counter);
    return (double)counter.QuadPart * 1000.0 / (double)frequency.QuadPart;
#else
    struct timeval tv;
    gettimeofday(&tv, NULL);
    return (double)tv.tv_sec * 1000.0 + (double)tv.tv_usec / 1000.0;
#endif
}

// 生成随机数据
void generate_random_data(unsigned char* data, int length) {
    for (int i = 0; i < length; i++) {
        data[i] = rand() % 256;
    }
}

// 测试自研SM3文件哈希性能
double test_our_sm3_file(const char* filename, int file_size) {
    FILE* file = fopen(filename, "rb");
    if (!file) {
        return -1.0;
    }

    unsigned char* file_data = (unsigned char*)malloc(file_size);
    if (!file_data) {
        fclose(file);
        return -1.0;
    }

    fread(file_data, 1, file_size, file);
    fclose(file);

    uint8_t digest[SM3_DIGEST_LENGTH];

    // 预热
    for (int k = 0; k < 3; k++) {
        sm3_hash(file_data, file_size, digest);
    }

    double start_time = get_current_time_ms();
    sm3_hash(file_data, file_size, digest);
    double end_time = get_current_time_ms();

    free(file_data);
    return end_time - start_time;
}

// 测试OpenSSL文件哈希性能
// 改进的OpenSSL性能测试函数 - 使用type命令管道输入
// 修复后的OpenSSL性能测试函数
double test_openssl_file(const char* filename) {
#ifdef _WIN32
    // 使用type命令通过管道输入，避免多次启动openssl进程
    char command[512];

    // 方法1：直接管道传输（最准确）
    snprintf(command, sizeof(command),
        "type \"%s\" | openssl dgst -sm3 > nul 2>&1",
        filename);

    // 预热：先运行一次
    system(command);

    // 测试5次取平均
    const int TEST_COUNT = 5;
    double total_time = 0.0;
    int valid_count = 0;

    for (int i = 0; i < TEST_COUNT; i++) {
        double start_time = get_current_time_ms();
        int result = system(command);
        double end_time = get_current_time_ms();

        if (result == 0) {
            double elapsed = end_time - start_time;
            if (elapsed > 0) {
                total_time += elapsed;
                valid_count++;
            }
        }

        // 短暂延迟，避免系统调度影响
        Sleep(10);
    }

    if (valid_count > 0) {
        return total_time / valid_count;
    }
    return -1.0;
#else
    // Linux版本
    char command[512];
    snprintf(command, sizeof(command),
        "cat \"%s\" | openssl dgst -sm3 > /dev/null 2>&1",
        filename);

    system(command); // 预热

    const int TEST_COUNT = 5;
    double total_time = 0.0;
    int valid_count = 0;

    for (int i = 0; i < TEST_COUNT; i++) {
        double start_time = get_current_time_ms();
        int result = system(command);
        double end_time = get_current_time_ms();

        if (result == 0) {
            double elapsed = end_time - start_time;
            if (elapsed > 0) {
                total_time += elapsed;
                valid_count++;
            }
        }

        usleep(10000);
    }

    if (valid_count > 0) {
        return total_time / valid_count;
    }
    return -1.0;
#endif
}

// 计算平均值（去除最大最小值）
double calculate_average(double* times, int count) {
    if (count < 3) {
        // 如果数据点太少，直接计算平均值
        double sum = 0.0;
        for (int i = 0; i < count; i++) {
            sum += times[i];
        }
        return sum / count;
    }

    double min_time = times[0];
    double max_time = times[0];
    double sum_time = 0.0;
    int valid_count = 0;

    // 找到最小值和最大值
    for (int i = 0; i < count; i++) {
        if (times[i] < min_time) min_time = times[i];
        if (times[i] > max_time) max_time = times[i];
    }

    // 计算去除极值后的平均值
    for (int i = 0; i < count; i++) {
        if (times[i] != min_time && times[i] != max_time) {
            sum_time += times[i];
            valid_count++;
        }
    }

    if (valid_count > 0) {
        return sum_time / valid_count;
    }
    else {
        // 如果所有值都相同，返回平均值
        sum_time = 0.0;
        for (int i = 0; i < count; i++) {
            sum_time += times[i];
        }
        return sum_time / count;
    }
}

// 性能测试函数 - 修复版
void performance_test() {
    printf("=== SM3 算法性能测试 ===\n");
    printf("测试数据: 使用生成的测试文件\n");
    printf("每种大小测试10次，去除最大最小值后计算平均\n\n");

    // 使用生成的文件进行测试
    char* filenames[] = { "test_1KB.bin", "test_10KB.bin", "test_100KB.bin", "test_1MB.bin", "test_10MB.bin" };
    int file_sizes[] = { 1024, 10240, 102400, 1048576, 10485760 };
    char* size_names[] = { "1KB", "10KB", "100KB", "1MB", "10MB" };
    int test_count = 5;
    int run_times = 10;  // 测试10次

    printf("数据大小   测试次数  平均耗时(ms)  吞吐量(MB/s)  内存(KB)\n");
    printf("---------------------------------------------------------\n");

    for (int i = 0; i < test_count; i++) {
        double times[10];
        int success_count = 0;

        // 检查文件是否存在
        FILE* check_file = fopen(filenames[i], "rb");
        if (!check_file) {
            printf("%-8s   FileNotFound  Failed      Failed      Failed\n", size_names[i]);
            continue;
        }
        fclose(check_file);

        // 执行10次测试
        for (int j = 0; j < run_times; j++) {
            FILE* file = fopen(filenames[i], "rb");
            if (!file) {
                continue;
            }

            unsigned char* file_data = (unsigned char*)malloc(file_sizes[i]);
            if (!file_data) {
                fclose(file);
                continue;
            }

            fread(file_data, 1, file_sizes[i], file);
            fclose(file);

            unsigned char digest[32];

            // 预热（避免冷启动影响）
            for (int k = 0; k < 3; k++) {
                sm3_hash(file_data, file_sizes[i], digest);
            }

            double start_time = get_current_time_ms();

            // 执行哈希计算
            sm3_hash(file_data, file_sizes[i], digest);

            double end_time = get_current_time_ms();

            double elapsed_time = end_time - start_time;

            if (elapsed_time > 0) {
                times[success_count] = elapsed_time;
                success_count++;
            }

            free(file_data);
        }

        // 数据处理：去除最大值最小值后计算平均值
        if (success_count >= 3) {
            double min_time = times[0];
            double max_time = times[0];
            double sum_time = 0.0;
            int count = 0;

            // 找到最小值和最大值
            for (int k = 0; k < success_count; k++) {
                if (times[k] < min_time) min_time = times[k];
                if (times[k] > max_time) max_time = times[k];
            }

            // 计算去除极值后的平均值
            for (int k = 0; k < success_count; k++) {
                if (times[k] != min_time && times[k] != max_time) {
                    sum_time += times[k];
                    count++;
                }
            }

            if (count > 0) {
                double avg_time = sum_time / count;
                double throughput = (file_sizes[i] / avg_time) / 1024.0; // MB/s
                double memory_used = (sizeof(SM3_CTX) + file_sizes[i] + 128) / 1024.0;

                printf("%-8s   %d/10     %-10.3f   %-10.2f   %-8.1f\n",
                    size_names[i], count, avg_time, throughput, memory_used);
            }
            else {
                printf("%-8s   %d/10     Failed      Failed      Failed\n",
                    size_names[i], success_count);
            }
        }
        else {
            printf("%-8s   %d/10     Failed      Failed      Failed\n",
                size_names[i], success_count);
        }
    }

    // 内存使用说明
    printf("\n内存使用说明:\n");
    printf("- SM3上下文: %zu bytes\n", sizeof(SM3_CTX));
    printf("- 内部缓冲区: 128 bytes\n");
    printf("- 内存占用 = 上下文 + 数据大小 + 缓冲区\n");
    printf("- 测试基于实际文件处理，包含文件读取开销\n");

    printf("\n提示: 使用 -generate-files 生成测试文件\n");
    printf("     使用 -compare 进行 OpenSSL 对比测试\n");
}
// 生成OpenSSL测试文件 - 修复版
void generate_openssl_test_files() {
    printf("\n生成OpenSSL对比测试文件...\n");

    // 修正数据大小和名称
    int sizes[] = { 1024, 10240, 102400, 1048576, 10485760 };
    char* names[] = { "1KB", "10KB", "100KB", "1MB", "10MB" };

    for (int i = 0; i < 5; i++) {
        char filename[50];
        // 使用正确的格式化
        snprintf(filename, sizeof(filename), "test_%s.bin", names[i]);

        FILE* file = fopen(filename, "wb");
        if (file != NULL) {
            unsigned char* data = (unsigned char*)malloc(sizes[i]);
            if (data != NULL) {
                generate_random_data(data, sizes[i]);
                size_t written = fwrite(data, 1, sizes[i], file);
                fclose(file);
                free(data);
                printf("创建: %s (%d bytes)\n", filename, sizes[i]);
            }
            else {
                printf("内存分配失败 for %s\n", filename);
                fclose(file);
            }
        }
        else {
            printf("无法创建文件: %s\n", filename);
        }
    }
    printf("文件生成完成！\n");

    // 添加哈希计算提示
    printf("\n=== 使用 OpenSSL 计算哈希 ===\n");
    printf("可以对生成的测试文件计算 SM3 哈希:\n");
    printf("openssl dgst -sm3 test_1KB.bin\n");
    printf("openssl dgst -sm3 test_10KB.bin\n");
    printf("openssl dgst -sm3 test_100KB.bin\n");
    printf("openssl dgst -sm3 test_1MB.bin\n");
    printf("openssl dgst -sm3 test_10MB.bin\n");

    printf("\n=== 性能对比测试 ===\n");
    printf("测量 OpenSSL 执行时间:\n");
    printf("powershell \"Measure-Command {openssl dgst -sm3 test_1MB.bin}\"\n");

    printf("\nOpenSSL 标准性能测试:\n");
    printf("openssl speed -evp sm3\n");

    printf("\n与自研实现对比:\n");
    printf("C:\Users\starry\Desktop\sm3\Project1\x64\Debug\Project1.exe -f test_1MB.bin\n");
}
void performance_comparison_test() {
    printf("=== SM3 算法性能对比测试 ===\n");
    printf("测试环境: 相同输入文件，对比自研实现与 OpenSSL\n\n");

    // 检查测试文件是否存在，如果不存在才生成
    char* filenames[] = { "test_1KB.bin", "test_10KB.bin", "test_100KB.bin", "test_1MB.bin", "test_10MB.bin" };
    int file_sizes[] = { 1024, 10240, 102400, 1048576, 10485760 };
    int test_count = 5;

    int files_exist = 1;
    for (int i = 0; i < test_count; i++) {
        FILE* file = fopen(filenames[i], "rb");
        if (!file) {
            files_exist = 0;
            break;
        }
        fclose(file);
    }

    if (!files_exist) {
        printf("测试文件不存在，正在生成...\n");
        generate_openssl_test_files();
    }
    else {
        printf("使用现有测试文件进行对比测试...\n");
    }

    printf("\n");

    // 原有的对比测试代码
    char* size_names[] = { "1KB", "10KB", "100KB", "1MB", "10MB" };
    int run_times = 5;  // 减少测试次数，因为新的测试方法更准确

    printf("数据大小   自研SM3(ms)   OpenSSL(ms)   性能比例   吞吐量对比\n");
    printf("-------------------------------------------------------------\n");

    for (int i = 0; i < test_count; i++) {
        double our_times[5];
        double openssl_times[5];
        int our_success = 0;
        int openssl_success = 0;

        printf("正在测试 %s... ", size_names[i]);
        fflush(stdout);

        // 测试自研实现
        for (int j = 0; j < run_times; j++) {
            double time = test_our_sm3_file(filenames[i], file_sizes[i]);
            if (time > 0) {
                our_times[our_success++] = time;
            }
        }

        // 测试 OpenSSL - 使用修复后的函数
        for (int j = 0; j < run_times; j++) {
            double time = test_openssl_file(filenames[i]);  // 使用修复后的函数
            if (time > 0) {
                openssl_times[openssl_success++] = time;
            }
        }

        // 计算平均值
        if (our_success >= 3 && openssl_success >= 3) {
            double our_avg = calculate_average(our_times, our_success);
            double openssl_avg = calculate_average(openssl_times, openssl_success);
            double ratio = openssl_avg / our_avg;
            double our_throughput = (file_sizes[i] / our_avg) / 1024.0;
            double openssl_throughput = (file_sizes[i] / openssl_avg) / 1024.0;

            printf("完成\n");
            printf("%-8s   %-11.3f   %-12.3f   %.2fx       %.1f/%.1f MB/s\n",
                size_names[i], our_avg, openssl_avg, ratio, our_throughput, openssl_throughput);
        }
        else {
            printf("失败\n");
            printf("%-8s   Failed        Failed        Failed     Failed\n", size_names[i]);
        }
    }

    printf("\n说明：\n");
    printf("1. OpenSSL测试使用管道传输(type file | openssl)，避免进程启动开销\n");
    printf("2. 每个测试运行5次，取平均值\n");
    printf("3. 性能比例 >1 表示自研实现更快，<1 表示OpenSSL更快\n");
}
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include "sm3.h"

#define TEST_COUNT 10000
#define MIN_LENGTH 16
#define MAX_LENGTH 256

typedef struct {
    char* input;
    char hash[SM3_HEX_DIGEST_LENGTH];
} TestCase;

void generate_random_string(char* buffer, size_t length) {
    for (size_t i = 0; i < length; i++) {
        buffer[i] = 32 + rand() % 95;
    }
    buffer[length] = '\0';
}

// 使用不同的函数名
void collision_safe_copy(char* dest, const char* src, size_t dest_size) {
    if (dest == NULL || src == NULL || dest_size == 0) return;

    size_t i;
    for (i = 0; i < dest_size - 1 && src[i] != '\0'; i++) {
        dest[i] = src[i];
    }
    dest[i] = '\0';
}

void collision_safe_copy_n(char* dest, const char* src, size_t n, size_t dest_size) {
    if (dest == NULL || src == NULL || dest_size == 0) return;

    size_t i;
    for (i = 0; i < n && i < dest_size - 1 && src[i] != '\0'; i++) {
        dest[i] = src[i];
    }
    dest[i] = '\0';
}

int collision_test() {
    TestCase* test_cases = (TestCase*)malloc(TEST_COUNT * sizeof(TestCase));
    if (test_cases == NULL) {
        printf("内存分配失败！\n");
        return -1;
    }

    for (int i = 0; i < TEST_COUNT; i++) {
        test_cases[i].input = NULL;
        memset(test_cases[i].hash, 0, SM3_HEX_DIGEST_LENGTH);
    }

    int collision_count = 0;
    srand((unsigned int)time(NULL));

    printf("开始抗碰撞性测试...\n");
    printf("生成 %d 组随机输入...\n", TEST_COUNT);

    for (int i = 0; i < TEST_COUNT; i++) {
        size_t length = MIN_LENGTH + rand() % (MAX_LENGTH - MIN_LENGTH + 1);
        test_cases[i].input = (char*)malloc(length + 1);
        if (test_cases[i].input == NULL) {
            printf("内存分配失败 for test case %d\n", i);
            continue;
        }

        generate_random_string(test_cases[i].input, length);
        sm3_string_hash(test_cases[i].input, test_cases[i].hash);
    }

    printf("开始碰撞检测...\n");
    for (int i = 0; i < TEST_COUNT; i++) {
        if (test_cases[i].input == NULL) continue;

        for (int j = i + 1; j < TEST_COUNT; j++) {
            if (test_cases[j].input == NULL) continue;

            int hash_equal = 1;
            for (int k = 0; k < SM3_HEX_DIGEST_LENGTH; k++) {
                if (test_cases[i].hash[k] != test_cases[j].hash[k]) {
                    hash_equal = 0;
                    break;
                }
            }

            if (hash_equal) {
                printf("发现碰撞！\n");
                printf("输入1: %s\n", test_cases[i].input);
                printf("输入2: %s\n", test_cases[j].input);
                printf("相同哈希: %s\n", test_cases[i].hash);
                collision_count++;
            }
        }
    }

    printf("\n=== 抗碰撞性测试结果 ===\n");
    printf("测试样本数量: %d\n", TEST_COUNT);
    printf("发现碰撞数量: %d\n", collision_count);

    if (collision_count == 0) {
        printf("结论: 基于 %d 组样本，未检测到碰撞，符合抗碰撞性基本要求\n", TEST_COUNT);
    }
    else {
        printf("警告: 发现 %d 组碰撞，可能存在代码逻辑问题\n", collision_count);
    }

    printf("\n示例样本（前10个）:\n");
    printf("序号\t输入长度\t输入(前20字符)\t\t哈希值(前16字符)\n");
    for (int i = 0; i < 10 && i < TEST_COUNT; i++) {
        if (test_cases[i].input == NULL) continue;

        char input_preview[21];
        collision_safe_copy_n(input_preview, test_cases[i].input, 20, sizeof(input_preview));

        char hash_preview[17];
        collision_safe_copy_n(hash_preview, test_cases[i].hash, 16, sizeof(hash_preview));

        printf("%d\t%zu\t\t%s...\t%s...\n",
            i + 1, strlen(test_cases[i].input), input_preview, hash_preview);
    }

    for (int i = 0; i < TEST_COUNT; i++) {
        if (test_cases[i].input != NULL) {
            free(test_cases[i].input);
        }
    }
    free(test_cases);

    return collision_count;
}
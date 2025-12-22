#include <stdio.h>
#include <string.h>
#include <stdint.h>
#include <stdlib.h>
#include "sm3.h"

#define TEST_COUNT 5

// 使用不同的函数名
size_t avalanche_safe_strlen(const char* str) {
    if (str == NULL) return 0;
    size_t len = 0;
    while (str[len] != '\0') len++;
    return len;
}

int count_bit_difference(const char* hex1, const char* hex2) {
    int diff_count = 0;

    for (int i = 0; i < SM3_DIGEST_LENGTH * 2; i++) {
        uint8_t c1 = hex1[i];
        uint8_t c2 = hex2[i];

        uint8_t bits1, bits2;
        if (c1 >= '0' && c1 <= '9') bits1 = c1 - '0';
        else bits1 = c1 - 'a' + 10;

        if (c2 >= '0' && c2 <= '9') bits2 = c2 - '0';
        else bits2 = c2 - 'a' + 10;

        for (int bit = 0; bit < 4; bit++) {
            if (((bits1 >> bit) & 1) != ((bits2 >> bit) & 1)) {
                diff_count++;
            }
        }
    }

    return diff_count;
}

void flip_bit(char* str, int byte_pos, int bit_pos) {
    if (str == NULL || byte_pos < 0 || bit_pos < 0 || bit_pos > 7) return;

    size_t len = avalanche_safe_strlen(str);
    if (byte_pos >= (int)len) return;

    str[byte_pos] ^= (1 << bit_pos);
}

// 使用不同的函数名
void avalanche_safe_copy(char* dest, const char* src, size_t dest_size) {
    if (dest == NULL || src == NULL || dest_size == 0) return;

    size_t i;
    for (i = 0; i < dest_size - 1 && src[i] != '\0'; i++) {
        dest[i] = src[i];
    }
    dest[i] = '\0';
}

void avalanche_test() {
    const char* original_input = "sm3_avalanche_test_2024";
    char* modified_input = (char*)malloc(256);
    if (modified_input == NULL) {
        printf("内存分配失败！\n");
        return;
    }

    char original_hash[SM3_HEX_DIGEST_LENGTH];
    char modified_hash[SM3_HEX_DIGEST_LENGTH];

    int flip_positions[TEST_COUNT][2] = {
        {0, 0}, {5, 3}, {10, 7}, {15, 2}, {18, 5}
    };

    printf("开始雪崩效应测试...\n");
    printf("原始输入: %s\n", original_input);
    sm3_string_hash(original_input, original_hash);
    printf("原始哈希 H0: %s\n\n", original_hash);

    printf("=== 雪崩效应测试结果 ===\n");
    printf("测试\t修改位置\t修改后输入\t\tH1哈希值\t\t差异比特数/128\n");
    printf("----------------------------------------------------------------\n");

    int total_diff_bits = 0;

    for (int i = 0; i < TEST_COUNT; i++) {
        avalanche_safe_copy(modified_input, original_input, 256);

        int byte_pos = flip_positions[i][0];
        int bit_pos = flip_positions[i][1];
        flip_bit(modified_input, byte_pos, bit_pos);

        sm3_string_hash(modified_input, modified_hash);

        int diff_bits = count_bit_difference(original_hash, modified_hash);
        total_diff_bits += diff_bits;

        printf("%d\t字节%d比特%d\t", i + 1, byte_pos + 1, bit_pos + 1);

        char preview[11];
        avalanche_safe_copy(preview, modified_input, sizeof(preview));
        printf("%s...\t", preview);

        char hash_preview[17];
        avalanche_safe_copy(hash_preview, modified_hash, sizeof(hash_preview));
        printf("%s...\t", hash_preview);

        printf("%d/%d\n", diff_bits, SM3_DIGEST_LENGTH * 8);
    }

    double avg_diff_bits = (double)total_diff_bits / TEST_COUNT;
    double avg_percentage = (avg_diff_bits / (SM3_DIGEST_LENGTH * 8)) * 100;

    printf("\n=== 统计结果 ===\n");
    printf("平均差异比特数: %.2f bits\n", avg_diff_bits);
    printf("平均差异比例: %.2f%%\n", avg_percentage);
    printf("标准要求: ≥128 bits (≥50%%)\n");
    printf("测试结论: %s\n",
        avg_diff_bits >= 128 ? "符合雪崩效应要求" : "不符合雪崩效应要求");

    free(modified_input);
}
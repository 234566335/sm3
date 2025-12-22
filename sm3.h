#define SM3_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>

#define SM3_BLOCK_SIZE 64
#define SM3_DIGEST_LENGTH 32
#define SM3_HEX_DIGEST_LENGTH (SM3_DIGEST_LENGTH * 2 + 1)

// 初始IV值
static const uint32_t SM3_IV[8] = {
    0x7380166F, 0x4914B2B9, 0x172442D7, 0xDA8A0600,
    0xA96F30BC, 0x163138AA, 0xE38DEE4D, 0xB0FB0E4E
};

// SM3上下文结构
typedef struct {
    uint32_t state[8];      // 中间哈希状态
    uint64_t count;         // 已处理消息位数
    uint8_t buffer[64];     // 消息缓冲区
} SM3_CTX;

// 函数声明
void sm3_init(SM3_CTX* ctx);
void sm3_update(SM3_CTX* ctx, const uint8_t* data, size_t len);
void sm3_final(SM3_CTX* ctx, uint8_t digest[SM3_DIGEST_LENGTH]);
void sm3_hash(const uint8_t* data, size_t len, uint8_t digest[SM3_DIGEST_LENGTH]);
void sm3_to_hex(const uint8_t digest[SM3_DIGEST_LENGTH], char* hex_str);
void sm3_string_hash(const char* str, char* hex_str);
int sm3_file_hash(const char* filename, char* hex_str);
int collision_test();
void avalanche_test();
double test_our_sm3_file(const char* filename, int file_size);
double test_openssl_file(const char* filename);
double calculate_average(double* times, int count);
double get_current_time_ms(void);
void generate_random_data(unsigned char* data, int length);
void performance_test();
void generate_openssl_test_files();
void performance_comparison_test();

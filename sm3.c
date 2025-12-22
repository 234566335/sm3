#include "sm3.h"

// 循环左移
#define ROTLEFT(x, n) (((x) << (n)) | ((x) >> (32 - (n))))

// 布尔函数FF_j
static uint32_t ff_j(uint32_t x, uint32_t y, uint32_t z, int j) {
    if (j >= 0 && j <= 15) {
        return x ^ y ^ z;
    }
    else { // 16 <= j <= 63
        return (x & y) | (x & z) | (y & z);
    }
}

// 布尔函数GG_j
static uint32_t gg_j(uint32_t x, uint32_t y, uint32_t z, int j) {
    if (j >= 0 && j <= 15) {
        return x ^ y ^ z;
    }
    else { // 16 <= j <= 63
        return (x & y) | ((~x) & z);
    }
}

// 置换函数P0
static uint32_t p_0(uint32_t x) {
    return x ^ ROTLEFT(x, 9) ^ ROTLEFT(x, 17);
}

// 置换函数P1
static uint32_t p_1(uint32_t x) {
    return x ^ ROTLEFT(x, 15) ^ ROTLEFT(x, 23);
}

// 初始化SM3上下文
void sm3_init(SM3_CTX* ctx) {
    memcpy(ctx->state, SM3_IV, sizeof(SM3_IV));
    ctx->count = 0;
    memset(ctx->buffer, 0, SM3_BLOCK_SIZE);
}

// 压缩函数
static void sm3_compress(uint32_t state[8], const uint8_t block[64]) {
    uint32_t w[68];
    uint32_t w1[64];
    uint32_t a, b, c, d, e, f, g, h;
    uint32_t ss1, ss2, tt1, tt2;
    int j;

    // 常量Tj - 关键：在函数内部动态创建
    uint32_t T[64];
    for (j = 0; j < 16; j++) {
        T[j] = 0x79CC4519;
    }
    for (j = 16; j < 64; j++) {
        T[j] = 0x7A879D8A;
    }

    // 消息扩展：将512位消息块划分为16个32位字
    for (j = 0; j < 16; j++) {
        w[j] = ((uint32_t)block[j * 4] << 24) |
            ((uint32_t)block[j * 4 + 1] << 16) |
            ((uint32_t)block[j * 4 + 2] << 8) |
            ((uint32_t)block[j * 4 + 3]);
    }

    // 继续扩展消息
    for (j = 16; j < 68; j++) {
        w[j] = p_1(w[j - 16] ^ w[j - 9] ^ ROTLEFT(w[j - 3], 15)) ^
            ROTLEFT(w[j - 13], 7) ^ w[j - 6];
    }

    // 计算W'
    for (j = 0; j < 64; j++) {
        w1[j] = w[j] ^ w[j + 4];
    }

    // 初始化寄存器
    a = state[0];
    b = state[1];
    c = state[2];
    d = state[3];
    e = state[4];
    f = state[5];
    g = state[6];
    h = state[7];

    // 64轮迭代
    for (j = 0; j < 64; j++) {
        ss1 = ROTLEFT((ROTLEFT(a, 12) + e + ROTLEFT(T[j], j)), 7);
        ss2 = ss1 ^ ROTLEFT(a, 12);
        tt1 = ff_j(a, b, c, j) + d + ss2 + w1[j];
        tt2 = gg_j(e, f, g, j) + h + ss1 + w[j];
        d = c;
        c = ROTLEFT(b, 9);
        b = a;
        a = tt1;
        h = g;
        g = ROTLEFT(f, 19);
        f = e;
        e = p_0(tt2);
    }

    // 更新状态
    state[0] ^= a;
    state[1] ^= b;
    state[2] ^= c;
    state[3] ^= d;
    state[4] ^= e;
    state[5] ^= f;
    state[6] ^= g;
    state[7] ^= h;
}

// 更新SM3计算
void sm3_update(SM3_CTX* ctx, const uint8_t* data, size_t len) {
    size_t i;
    size_t index = (size_t)(ctx->count / 8) % SM3_BLOCK_SIZE;

    ctx->count += len * 8;

    // 处理缓冲区中的现有数据
    if (index > 0) {
        size_t space = SM3_BLOCK_SIZE - index;

        if (len < space) {
            memcpy(ctx->buffer + index, data, len);
            return;
        }
        else {
            memcpy(ctx->buffer + index, data, space);
            sm3_compress(ctx->state, ctx->buffer);
            data += space;
            len -= space;
        }
    }

    // 处理完整的块
    while (len >= SM3_BLOCK_SIZE) {
        sm3_compress(ctx->state, data);
        data += SM3_BLOCK_SIZE;
        len -= SM3_BLOCK_SIZE;
    }

    // 保存剩余数据到缓冲区
    if (len > 0) {
        memcpy(ctx->buffer, data, len);
    }
}

// 完成SM3计算，输出最终哈希值
void sm3_final(SM3_CTX* ctx, uint8_t digest[SM3_DIGEST_LENGTH]) {
    size_t index = (size_t)(ctx->count / 8) % SM3_BLOCK_SIZE;
    uint64_t bit_count = ctx->count;

    // 添加填充：先添加一个1位
    ctx->buffer[index++] = 0x80;

    // 如果当前块空间不足，处理当前块并开始新块
    if (index > 56) {
        while (index < SM3_BLOCK_SIZE) {
            ctx->buffer[index++] = 0;
        }
        sm3_compress(ctx->state, ctx->buffer);
        index = 0;
    }

    // 填充0
    while (index < 56) {
        ctx->buffer[index++] = 0;
    }

    // 添加消息长度（64位，大端序）
    ctx->buffer[56] = (uint8_t)(bit_count >> 56);
    ctx->buffer[57] = (uint8_t)(bit_count >> 48);
    ctx->buffer[58] = (uint8_t)(bit_count >> 40);
    ctx->buffer[59] = (uint8_t)(bit_count >> 32);
    ctx->buffer[60] = (uint8_t)(bit_count >> 24);
    ctx->buffer[61] = (uint8_t)(bit_count >> 16);
    ctx->buffer[62] = (uint8_t)(bit_count >> 8);
    ctx->buffer[63] = (uint8_t)(bit_count);

    sm3_compress(ctx->state, ctx->buffer);

    // 将状态转换为大端序字节数组
    for (int i = 0; i < 8; i++) {
        digest[i * 4] = (uint8_t)(ctx->state[i] >> 24);
        digest[i * 4 + 1] = (uint8_t)(ctx->state[i] >> 16);
        digest[i * 4 + 2] = (uint8_t)(ctx->state[i] >> 8);
        digest[i * 4 + 3] = (uint8_t)(ctx->state[i]);
    }

    // 清理上下文
    memset(ctx, 0, sizeof(SM3_CTX));
}

// 计算SM3哈希值（便捷函数）
void sm3_hash(const uint8_t* data, size_t len, uint8_t digest[SM3_DIGEST_LENGTH]) {
    SM3_CTX ctx;
    sm3_init(&ctx);
    sm3_update(&ctx, data, len);
    sm3_final(&ctx, digest);
}

// 将哈希值转换为十六进制字符串
void sm3_to_hex(const uint8_t digest[SM3_DIGEST_LENGTH], char* hex_str) {
    static const char hex_digits[] = "0123456789abcdef";
    for (int i = 0; i < SM3_DIGEST_LENGTH; i++) {
        hex_str[i * 2] = hex_digits[digest[i] >> 4];
        hex_str[i * 2 + 1] = hex_digits[digest[i] & 0x0F];
    }
    hex_str[SM3_DIGEST_LENGTH * 2] = '\0';
}

void sm3_string_hash(const char* str, char* hex_str) {
    uint8_t digest[SM3_DIGEST_LENGTH];
    sm3_hash((const uint8_t*)str, strlen(str), digest);
    sm3_to_hex(digest, hex_str);
}

int sm3_file_hash(const char* filename, char* hex_str) {
    FILE* file = fopen(filename, "rb");
    if (!file) {
        return -1;
    }

    SM3_CTX ctx;
    uint8_t buffer[4096];
    size_t bytes_read;

    sm3_init(&ctx);

    while ((bytes_read = fread(buffer, 1, sizeof(buffer), file)) > 0) {
        sm3_update(&ctx, buffer, bytes_read);
    }

    uint8_t digest[SM3_DIGEST_LENGTH];
    sm3_final(&ctx, digest);
    sm3_to_hex(digest, hex_str);
    /*空，[System.IO.File]::WriteAllBytes("C:\Users\starry\Desktop\sm3\empty.txt", [byte[]]@())
    * 
    Set-Content -Path "C:\Users\starry\Desktop\sm3\empty.txt" -Value "a" -Encoding Ascii

    $payload56 = "a" * 56
    [System.IO.File]::WriteAllText("C:\Users\starry\Desktop\sm3\empty.txt", $payload56, [System.Text.Encoding]::ASCII)

    $payload1024 = "a" * 1024
    [System.IO.File]::WriteAllText("C:\Users\starry\Desktop\sm3\empty.txt", $payload1024, [System.Text.Encoding]::ASCII)
    */

    fclose(file);
    return 0;
}
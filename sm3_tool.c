#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include "sm3.h"

void print_usage(const char* program_name) {
    printf("SM3 Hash Algorithm Tool\n");
    printf("Usage: %s [options] [input]\n", program_name);
    printf("\nBasic Hashing:\n");
    printf("  -s <string>        Hash a string\n");
    printf("  -f <filename>      Hash a file\n");
    printf("\nTesting & Verification:\n");
    printf("  -v                 Run standard test vectors\n");
    printf("  -collision         Run collision resistance test (10000 samples)\n");
    printf("  -avalanche         Run avalanche effect test\n");
    printf("\nPerformance Analysis:\n");
    printf("  -performance       Run performance benchmark test\n");
    printf("  -generate-files    Generate test files for OpenSSL comparison\n");
    printf("  -compare           Run OpenSSL performance comparison\n");
    printf("\nHelp:\n");
    printf("  -h                 Show this help message\n");
    printf("\nExamples:\n");
    printf("  %s -s \"abc\"                    # Hash a string\n", program_name);
    printf("  %s -f empty.txt              # Hash a file\n", program_name);
    printf("  %s -v                           # Run standard tests\n", program_name);
    printf("  %s -collision                   # Test collision resistance\n", program_name);
    printf("  %s -avalanche                   # Test avalanche effect\n", program_name);
    printf("  %s -performance                 # Performance benchmark\n", program_name);
    printf("  %s -generate-files              # Create test files\n", program_name);
    printf("  %s -compare              # Compare With OpenSSL\n", program_name);
}

void run_standard_tests() {
    printf("Running SM3 Standard Test Vectors:\n");
    printf("==================================\n");

    // ≤‚ ‘”√¿˝1: ø’◊÷∑˚¥Æ
    {
        char hex_str[SM3_HEX_DIGEST_LENGTH];
        sm3_string_hash("", hex_str);
        printf("Test 1 - Empty string:\n");
        printf("  Input:    \"\"\n");
        printf("  Expected: 1ab21d8355cfa17f8e61194831e81a8f22bec8c728fefb747ed035eb5082aa2b\n");
        printf("  Actual:   %s\n", hex_str);
        printf("  Result:   %s\n\n",
            strcmp(hex_str, "1ab21d8355cfa17f8e61194831e81a8f22bec8c728fefb747ed035eb5082aa2b") == 0 ? "PASS" : "FAIL");
    }

    // ≤‚ ‘”√¿˝2: "abc"
    {
        char hex_str[SM3_HEX_DIGEST_LENGTH];
        sm3_string_hash("abc", hex_str);
        printf("Test 2 - \"abc\":\n");
        printf("  Input:    \"abc\"\n");
        printf("  Expected: 66c7f0f462eeedd9d1f2d46bdc10e4e24167c4875cf2f7a2297da02b8f4ba8e0\n");
        printf("  Actual:   %s\n", hex_str);
        printf("  Result:   %s\n\n",
            strcmp(hex_str, "66c7f0f462eeedd9d1f2d46bdc10e4e24167c4875cf2f7a2297da02b8f4ba8e0") == 0 ? "PASS" : "FAIL");
    }

    // ≤‚ ‘”√¿˝3: ≥§◊÷∑˚¥Æ
    {
        const char* long_str = "abcdabcdabcdabcdabcdabcdabcdabcdabcdabcdabcdabcdabcdabcdabcdabcd";
        char hex_str[SM3_HEX_DIGEST_LENGTH];
        sm3_string_hash(long_str, hex_str);
        printf("Test 3 - Long string:\n");
        printf("  Input:    \"abcdabcdabcdabcdabcdabcdabcdabcdabcdabcdabcdabcdabcdabcdabcdabcd\"\n");
        printf("  Expected: debe9ff92275b8a138604889c18e5a4d6fdb70e5387e5765293dcba39c0c5732\n");
        printf("  Actual:   %s\n", hex_str);
        printf("  Result:   %s\n\n",
            strcmp(hex_str, "debe9ff92275b8a138604889c18e5a4d6fdb70e5387e5765293dcba39c0c5732") == 0 ? "PASS" : "FAIL");
    }
}

int main(int argc, char* argv[]) {
    if (argc < 2) {
        print_usage(argv[0]);
        return 1;
    }

    if (strcmp(argv[1], "-s") == 0) {
        if (argc < 3) {
            printf("Error: Missing string argument for -s\n");
            return 1;
        }
        char hex_str[SM3_HEX_DIGEST_LENGTH];
        sm3_string_hash(argv[2], hex_str);
        printf("SM3 hash of \"%s\":\n%s\n", argv[2], hex_str);
    }
    else if (strcmp(argv[1], "-f") == 0) {
        if (argc < 3) {
            printf("Error: Missing filename argument for -f\n");
            return 1;
        }
        char hex_str[SM3_HEX_DIGEST_LENGTH];
        if (sm3_file_hash(argv[2], hex_str) == 0) {
            printf("SM3 hash of file \"%s\":\n%s\n", argv[2], hex_str);
        }
        else {
            printf("Error: Cannot open file \"%s\"\n", argv[2]);
            return 1;
        }
    }
    else if (strcmp(argv[1], "-v") == 0) {
        run_standard_tests();
    }
    else if (strcmp(argv[1], "-h") == 0) {
        print_usage(argv[0]);
    }

    else if (strcmp(argv[1], "-collision") == 0) {
        collision_test();
    }
    else if (strcmp(argv[1], "-avalanche") == 0) {
        avalanche_test();
    }
    else if (strcmp(argv[1], "-performance") == 0) {
        performance_test();
    }
    else if (strcmp(argv[1], "-generate-files") == 0) {
        generate_openssl_test_files();
    }
    else if (strcmp(argv[1], "-compare") == 0) {
        performance_comparison_test();
    }
    else {
        printf("Error: Unknown option '%s'\n", argv[1]);
        print_usage(argv[0]);
        return 1;
    }

    return 0;
}


#include "zrpc.h"

#include <stdlib.h>
#include <string.h>
#include <stddef.h>

static unsigned int crc32_table[ZRPC_CRC32_TABLE_LENGTH] = {0};

static void __attribute__((constructor(1000))) init_crc32_table() {
    unsigned int crc;

    for (int i = 0; i < ZRPC_CRC32_TABLE_LENGTH; ++i) {
        crc = i;
        for (int j = 0; j < 8; ++j) {
            if (crc & 1)
                crc = (crc >> 1) ^ 0xEDB88320;
            else
                crc >>= 1;
        }
        crc32_table[i] = crc;
    }
}

static unsigned int calc_crc32(const unsigned char* data, size_t length) {
    unsigned int crc = 0xFFFFFFFF;
    for (size_t i = 0; i < length; ++i) {
        crc = (crc >> 8) ^ crc32_table[(crc ^ data[i]) & 0xFF];
    }
    return ~crc;
}

int check_packet(unsigned char *payload, int length, unsigned int crc) {

    unsigned checksum = calc_crc32(payload, length);

    if (checksum != crc) {
        return 1;
    }
    return 0;
}

void *zrpc_malloc(size_t size){
    return malloc(size);
}

void zrpc_free(void *ptr){
    return free(ptr);
}

char *zrpc_header_encode(char *msg){

    char *header = zrpc_malloc(ZRPC_HEADER_LENGTH);

    unsigned int crc32 = calc_crc32(msg, strlen(msg));
    *(unsigned int *)header = crc32;
    *(unsigned short *)(header + 4) = (unsigned short)strlen(msg);

    return header;
}
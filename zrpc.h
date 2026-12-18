#ifndef __ZRPC_H__
#define __ZRPC_H__

#include "cJSON.h"



#define ZRPC_HEADER_LENGTH  6
#define ZRPC_CRC32_TABLE_LENGTH 256

int check_packet(unsigned char *payload, int length, unsigned int crc);
char *zrpc_header_encode(char *msg);


void *zrpc_malloc(size_t size);
void zrpc_free(void *ptr);

#endif
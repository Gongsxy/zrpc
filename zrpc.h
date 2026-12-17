#ifndef __ZRPC_H__
#define __ZRPC_H__

#define ZRPC_HEADER_LENGTH  6
#define ZRPC_CRC32_TABLE_LENGTH 256

int check_packet(unsigned char *payload, int length, unsigned int crc);


#endif


#include "zrpc.h"

#include <stdlib.h>
#include <string.h>
#include <stddef.h>
#include <unistd.h>
#include <fcntl.h>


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

static unsigned int calc_crc32(const unsigned char* data, size_t length) {//做校验和计算的函数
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

char *zrpc_header_encode(char *msg){// 算出头包6字节

    char *header = zrpc_malloc(ZRPC_HEADER_LENGTH);

    unsigned int crc32 = calc_crc32(msg, strlen(msg));
    *(unsigned int *)header = crc32;
    *(unsigned short *)(header + 4) = (unsigned short)strlen(msg);

    return header;
}

#define ZRPC_PARAMS_MAX_COUNT       16
struct zrpc_func{
    char *method;
    char *params[ZRPC_PARAMS_MAX_COUNT];
    char *types[ZRPC_PARAMS_MAX_COUNT];
    int count;
    char *rettype;

    struct zrpc_func *next;
}

char *zrpc_server_ip;
short zrpc_server_port;

struct zrpc_func *zrpc_caller_table = NULL;

// register.json

char *zrpc_read_register_config(char *filename){
    int fd = open(filename, O_RDONLY);
    if (fd == -1){
        perror("open");
        return NULL;
    }

    off_t file_size = lseek(fd, 0, SEEK_END);
    lseek(fd, 0, SEEK_SET);

    char *buffer = zrpc_malloc(file_size + 1);
    if(buffer == NULL){
        perror("malloc");
        close(fd);
        return NULL;
    }

    int bytes_read = read(fd, buffer, file_size);
    buffer[bytes_read] = '\0';
    
    close(fd);
    return buffer;

}   


char *zrpc_decode_register_json(char *json){

    cJSON *root = cJSON_Parse(json);

    cJSON *cjson_remote = cJSON_GetObjectItem(root, "remote");
    zrpc_server_ip = cJSON_GetStringValue(cjson_remote);

    cJSON *cjson_port = cJSON_GetObjectItem(root, "port");
    zrpc_server_port = cjson_port->valueint;

    cJSON *cjson_config = cJSON_GetObjectItem(root, "config");
    int config_size = cJSON_GetArraySize(cjson_config);

    int i = 0;
    cJSON *param = NULL;
    for(i = 0; i < config_size; i++){
        struct zrpc_func *func = (struct zrpc_func *)zrpc_malloc(sizeof(struct zrpc_func));
        assert(func != NULL);
        memset(func , 0, sizeof(struct zrpc_func));

        iter = cJSON_GetArrayItem(cjson_config, i);

        cJSON *method = cJSON_GetObjectItem(iter, "method");
        func->method = method->valuestring;

        cJSON *rettype = cJSON_GetObjectItem(iter, "rettype");
        func->rettype = method->valuestring;

        cJSON *params = cJSON_GetObjectItem(iter, "params");
        int params_size = cJSON_GetArraySize(params);

        cJSON *types = cJSON_GetArrayItem(iter, "types");
        int types_size = cJSON_GetArraySize(types);

        assert(params_size == types_size);

        int j = 0;
        for(j = 0; j < params_size; j++){
            cJSON *param = cJSON_GetArrayItem(params, j);
            func->params[j] = param->valuestring;

            cJSON *type = cJSON_GetArrayItem(types, j);
            func->types[j] = type->valuestring;
        }

        func->count = params_size;

        func->next = zrpc_caller_table;
        zrpc_caller_table = func;
    }
    return 0;
}


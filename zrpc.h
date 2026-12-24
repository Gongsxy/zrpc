#ifndef __ZRPC_H__
#define __ZRPC_H__

#include "cJSON.h"



#define ZRPC_HEADER_LENGTH  6
#define ZRPC_CRC32_TABLE_LENGTH 256


#define ZRPC_PARAMS_MAX_COUNT       16


typedef char *(*zrpc_callback_t)(char *request);



struct zrpc_task{
    char *method;
    unsigned int callerid;
};


extern char *zrpc_server_ip;
extern unsigned short zrpc_server_port;



typedef char *(*zrpc_response_json_encode_handler)(cJSON *params, struct zrpc_task *task);

struct zrpc_func{
    char *method;
    char *params[ZRPC_PARAMS_MAX_COUNT];
    char *types[ZRPC_PARAMS_MAX_COUNT];
    int count;
    char *rettype;

    zrpc_response_json_encode_handler handler;

    struct zrpc_func *next;
};


int check_packet(unsigned char *payload, int length, unsigned int crc);
char *zrpc_header_encode(char *msg);


void *zrpc_malloc(size_t size);
void zrpc_free(void *ptr);

char *zrpc_read_register_config(char *filename);
int zrpc_decode_register_json(char *json);

struct zrpc_func *zrpc_get_caller_table();
int zrpc_get_callerid();


int zrpc_load_register(char *filename);
// char *zrpc_response_json_decode(char *response);


// server
void zrpc_set_callback(zrpc_callback_t callback);
int zrpc_server_start(unsigned short port);


// client
char *zrpc_client_session(char *request);
char *zrpc_request_json_encode(int numargs, ...);
char *zrpc_response_json_decode(char *json);

int send_all(int fd, const void *buf, size_t len);
int recv_all(int fd, void *buf, size_t len);

#endif
#define _GNU_SOURCE
#include <dlfcn.h>
#include <stdarg.h>
#include <stdlib.h>
#include <string.h>
#include <stddef.h>
#include <unistd.h>
#include <fcntl.h>
#include <assert.h>
#include <stdio.h>
#include <arpa/inet.h>
#include <errno.h>
#include <sys/socket.h>
#include <netdb.h>


#include "zrpc.h"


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


char *zrpc_server_ip;
unsigned short zrpc_server_port;

struct zrpc_func *zrpc_caller_table = NULL;

// register.json

char *zrpc_read_register_config(char *filename){ // Read config and malloc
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



#define ZRPC_METHOD_LIBSO       "./libzrpc_method.so"
void *dlh = NULL;

void *zrpc_method_find(char *funcname){

    if(dlh == NULL){   // CAS --> compare and swap
        dlh = dlopen(ZRPC_METHOD_LIBSO, RTLD_LAZY);
        if(dlh == NULL) return NULL;
    }
    
    void *method = dlsym(dlh, funcname);
    if(method == NULL) return NULL;

    return method;
}


int zrpc_decode_register_json(char *json){// load json and insert chain

    cJSON *root = cJSON_Parse(json);

    cJSON *cjson_remote = cJSON_GetObjectItem(root, "remote");
    zrpc_server_ip = cJSON_GetStringValue(cjson_remote);

    cJSON *cjson_port = cJSON_GetObjectItem(root, "port");
    zrpc_server_port = cjson_port->valueint;

    cJSON *cjson_config = cJSON_GetObjectItem(root, "config");
    int config_size = cJSON_GetArraySize(cjson_config);

    int i = 0;
    cJSON *iter = NULL;
    for(i = 0; i < config_size; i++){
        struct zrpc_func *func = (struct zrpc_func *)zrpc_malloc(sizeof(struct zrpc_func));
        assert(func != NULL);
        memset(func , 0, sizeof(struct zrpc_func));

        iter = cJSON_GetArrayItem(cjson_config, i);

        cJSON *method = cJSON_GetObjectItem(iter, "method");
        func->method = method->valuestring;

        cJSON *rettype = cJSON_GetObjectItem(iter, "rettype");
        func->rettype = rettype->valuestring;

        cJSON *params = cJSON_GetObjectItem(iter, "params");
        int params_size = cJSON_GetArraySize(params);

        cJSON *types = cJSON_GetObjectItem(iter, "types");
        int types_size = cJSON_GetArraySize(types);

        assert(params_size == types_size);

        int j = 0;
        for(j = 0; j < params_size; j++){
            cJSON *param = cJSON_GetArrayItem(params, j);
            func->params[j] = param->valuestring;

            cJSON *type = cJSON_GetArrayItem(types, j);
            func->types[j] = type->valuestring;
        }

        char methodname[64] = {0};
        snprintf(methodname, 64, "zrpc_response_json_encode_%s", func->method);
        
        func->handler = (zrpc_response_json_encode_handler)zrpc_method_find(methodname);

        func->count = params_size;

        func->next = zrpc_caller_table;
        zrpc_caller_table = func;
    }
    return 0;
}


int zrpc_load_register(char *filename){ // read json and load 

    char *conf = zrpc_read_register_config(filename);
    int ret = zrpc_decode_register_json(conf);

    free(conf);

    return ret;
}



char *zrpc_read_method(char *filename){// Read config and malloc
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



void zrpc_padding_rpc_name(char *name, struct zrpc_func *zrpc_table){
    int i = 0;
    for(i = 0; i < zrpc_table->count; i++){

        sprintf(name + strlen(name), "%s %s",zrpc_table->types[i],zrpc_table->params[i]);

        if(i != zrpc_table->count - 1){
            sprintf(name + strlen(name), ", ");
        }
    }
    sprintf(name + strlen(name), ")");
}

void zrpc_get_origin_name(char *origin_name, struct zrpc_func *zrpc_table){
    sprintf(origin_name, "%s %s(",zrpc_table->rettype,zrpc_table->method);
    zrpc_padding_rpc_name(origin_name, zrpc_table);
}

void zrpc_get_zrpc_name(char *zrpc_name, struct zrpc_func *zrpc_table){
    sprintf(zrpc_name, "%s zrpc_%s(",zrpc_table->rettype,zrpc_table->method);
    zrpc_padding_rpc_name(zrpc_name, zrpc_table);

}

void zrpc_get_response_name(char *response_name, struct zrpc_func *zrpc_table){

    sprintf(response_name,
            "char *zrpc_response_json_encode_%s(cJSON *params, struct zrpc_task *task)",
            zrpc_table->method);
    
}


int zrpc_parse_json(char *json){

    cJSON *root = cJSON_Parse(json);

    cJSON *cjson_config = cJSON_GetObjectItem(root, "config");
    int config_size = cJSON_GetArraySize(cjson_config);

    int i = 0;
    cJSON *iter = NULL;
    for(i = 0; i < config_size; i++){
        struct zrpc_func *func = (struct zrpc_func *)zrpc_malloc(sizeof(struct zrpc_func));
        assert(func != NULL);
        memset(func , 0, sizeof(struct zrpc_func));

        iter = cJSON_GetArrayItem(cjson_config, i);

        cJSON *method = cJSON_GetObjectItem(iter, "method");
        func->method = method->valuestring;

        cJSON *rettype = cJSON_GetObjectItem(iter, "rettype");
        func->rettype = rettype->valuestring;

        cJSON *params = cJSON_GetObjectItem(iter, "params");
        int params_size = cJSON_GetArraySize(params);

        cJSON *types = cJSON_GetObjectItem(iter, "types");
        int types_size = cJSON_GetArraySize(types);

        assert(params_size == types_size);

        int j = 0;
        for(j = 0; j < params_size; j++){
            cJSON *param = cJSON_GetArrayItem(params, j);
            func->params[j] = param->valuestring;

            cJSON *type = cJSON_GetArrayItem(types, j);
            func->types[j] = type->valuestring;
        }

        char methodname[64] = {0};
        snprintf(methodname, 64, "zrpc_response_json_encode_%s", func->method);
        
        func->handler = (zrpc_response_json_encode_handler)zrpc_method_find(methodname);

        func->count = params_size;

        func->next = zrpc_caller_table;
        zrpc_caller_table = func;
    }
    return 0;
}

#define RPC_METHOD_C        "./zrpc_method.c"
#define RPC_METHOD_H        "./zrpc_method.h"

void zrpc_origin_generate(FILE *fp, char *name){// add {}
    fseek(fp, 0, SEEK_END);
    fprintf(fp, "\n%s{\n\n}\n", name);
}

void zrpc_name_generate(FILE *fp, char *name){// zrpc_ add {}
    fseek(fp, 0, SEEK_END);
    fprintf(fp, "\n%s{\n\n}\n", name);
}

void zrpc_response_generate(FILE *fp, char *name){// zrpc_response_json_encode_ add {}
    fseek(fp, 0, SEEK_END);
    fprintf(fp, "\n%s{\n\n}\n", name);
}

void zrpc_head_generate(FILE *fp, char *name){
    
    char line[1024] = {0};
    long pos = 0;

    rewind(fp);

    while(1){

        pos = ftell(fp);

        if(pos == -1) return;

        if(fgets(line, sizeof(line), fp) == NULL) break;

        if(strncmp(line, "#endif", 6) == 0){

            if(fgetc(fp) != EOF || ferror(fp)) return;

            if(fseek(fp, pos, SEEK_SET) != 0) return;

            fprintf(fp, "%s;\n", name);

            fprintf(fp, "#endif\n");

            break;
        }
    }
    
}

int zrpc_decode_method_json_find(void){// load json and insert chain

    FILE *method_c = fopen(RPC_METHOD_C, "r+");    
    if(!method_c) return -1;

    char line[1024] = {0};
    struct zrpc_func *zrpc_table = zrpc_get_caller_table();
    
    for(zrpc_table; zrpc_table != NULL; zrpc_table = zrpc_table->next){
        
        char *origin_name = zrpc_malloc(128);
        if(!origin_name) return -1;
        int origin_found = 0;

        char *zrpc_name = zrpc_malloc(128);
        if(!zrpc_name) return -1;
        int zrpc_found = 0;

        char *zrpc_response_name = zrpc_malloc(128);
        if(!zrpc_response_name) return -1;
        int zrpc_response_found = 0;

        zrpc_get_origin_name(origin_name, zrpc_table);
        zrpc_get_zrpc_name(zrpc_name, zrpc_table);
        zrpc_get_response_name(zrpc_response_name, zrpc_table);

        rewind(method_c);

        while(fgets(line, 1024, method_c) != NULL){
            
            if(origin_found == 0){
                if(strstr(line, origin_name) != NULL){
                    origin_found = 1;
                }
            }
            if(zrpc_found == 0){
                if(strstr(line, zrpc_name) != NULL){
                    zrpc_found = 1;
                }
            }
            if(zrpc_response_found == 0){
                if(strstr(line, zrpc_response_name) != NULL){
                    zrpc_response_found = 1;
                }
            }

            if(origin_found && zrpc_found && zrpc_response_found){
                break;
            }
            
        }

        if(origin_found == 0 && !ferror(method_c)){
            zrpc_origin_generate(method_c, origin_name);
        }
        if(zrpc_found == 0 && !ferror(method_c)){
            zrpc_name_generate(method_c, zrpc_name);
        }
        if(zrpc_response_found == 0 && !ferror(method_c)){
            zrpc_response_generate(method_c, zrpc_response_name);
        }

        zrpc_free(origin_name);
        zrpc_free(zrpc_name);
        zrpc_free(zrpc_response_name);

    }
    
    fclose(method_c);
    return 0;
}

int zrpc_decode_method_head_json_find(void){


    FILE *method_h = fopen(RPC_METHOD_H, "r+");    
    if(!method_h) return -1;

    char line[1024] = {0};
    struct zrpc_func *zrpc_table = zrpc_get_caller_table();
    
    for(zrpc_table; zrpc_table != NULL; zrpc_table = zrpc_table->next){
        
        char *origin_name = zrpc_malloc(128);
        if(!origin_name) return -1;
        int origin_found = 0;

        zrpc_get_origin_name(origin_name, zrpc_table);

        rewind(method_h);

        while(fgets(line, 1024, method_h) != NULL){

            if(strstr(line, origin_name) != NULL){
                origin_found = 1;
                break;
            }
            
        }

        if(origin_found == 0 && !ferror(method_h)){
            zrpc_head_generate(method_h, origin_name);
        }

        zrpc_free(origin_name);

    }
    
    fclose(method_h);
    return 0;

}

int zrpc_load_register_produce(char *filename){ // read json and load 

    char *conf = zrpc_read_register_config(filename);
    int ret = zrpc_parse_json(conf);

    free(conf);

    if(ret != 0) return -1;

    ret = zrpc_decode_method_json_find();
    if(ret != 0) return -1;

    ret = zrpc_decode_method_head_json_find();
    if(ret != 0) return -1;

    return 0;
}



struct zrpc_func *zrpc_get_caller_table(){
    return zrpc_caller_table;
}

int zrpc_global_callerid = 0;
int zrpc_get_callerid(){// increase callerid
    return ++zrpc_global_callerid; // automic
}


const char *zrpc_caller_name(){

   void *return_addr =  __builtin_return_address(1);
    Dl_info info;
    if(0 != dladdr(return_addr, &info) && info.dli_sname != NULL){
        return info.dli_sname;
    }
    return 0;
}


int connect_tcpserver(const char *ip, unsigned short port) {

    int connfd = socket(AF_INET, SOCK_STREAM, 0);

    struct sockaddr_in server_addr;
    memset(&server_addr, 0, sizeof(struct sockaddr_in));

    server_addr.sin_family = AF_INET;
    server_addr.sin_addr.s_addr = inet_addr(ip);
    server_addr.sin_port = htons(port);

    if (0 != connect(connfd, (struct sockaddr*)&server_addr, sizeof(struct sockaddr_in))) {
        perror("connect");
        return -1;
    }

    return connfd;

}



int recv_all(int fd, void *buf, size_t len){
    size_t total = 0;
    char *p = buf;

    while (total < len) {

        ssize_t ret = recv(fd, p + total, len - total, 0);

        if (ret == 0) return -1; // 对端关闭连接

        if (ret < 0) {
            // 被信号中断，重新接收
            if (errno == EINTR) continue;
            return -1;
        }

        // 累计已接收的字节数
        total += ret;
    }

    return 0;
}


int send_all(int fd, const void *buf, size_t len){
    size_t total = 0;
    const char *p = buf;

    while (total < len) {

        ssize_t ret = send(fd, p + total, len - total, MSG_NOSIGNAL);

        if (ret < 0) {

            if (errno == EINTR) continue;

            return -1;
        }

        if (ret == 0) return -1;

        total += ret;
    }

    return 0;
}


char *zrpc_client_session(char *request){
    // send json and recv json

    // const char *ip = "192.168.159.137";
    // unsigned short port = 9096;

    int connfd = connect_tcpserver(zrpc_server_ip, zrpc_server_port);

    if (connfd < 0) return NULL;

    char *header = zrpc_header_encode(request);

    if (header == NULL) {
        close(connfd);
        return NULL;
    }

    if (send_all(connfd, header, ZRPC_HEADER_LENGTH) < 0) {
        zrpc_free(header);
        close(connfd);
        return NULL;
    }

    zrpc_free(header);

    if (send_all(connfd, request, strlen(request)) < 0) {
        close(connfd);
        return NULL;
    }

    // recv
    char resheader[ZRPC_HEADER_LENGTH] = {0};

    if (recv_all(connfd, resheader, ZRPC_HEADER_LENGTH) < 0) {
        close(connfd);
        return NULL;
    }

    unsigned short length;

    memcpy(&length, resheader + 4, sizeof(length));

    if (length == 0) {
        close(connfd);
        return NULL;
    }

    char *payload = zrpc_malloc((length + 1) * sizeof(char ));
    if (!payload) {
        close(connfd);
        return NULL;
    }

    if (recv_all(connfd, payload, length) < 0) {
        zrpc_free(payload);
        close(connfd);
        return NULL;
    }

    payload[length] = '\0';

    close(connfd);

    return payload;
}


char *zrpc_request_json_encode(int numargs, ...){ // Marshal request to json 

    cJSON *root = cJSON_CreateObject();

    const char *method = zrpc_caller_name();
    cJSON_AddStringToObject(root, "method", method);

    struct zrpc_func *func = zrpc_get_caller_table();
    while(func){
        if(strcmp(func->method, method) == 0) break;

        func = func->next;
    }
    
    if (func == NULL) return NULL;

    cJSON *params = cJSON_CreateObject();

    va_list args;
    va_start(args, numargs);

    int i = 0;
    for(i = 0; i < func->count; i++){

        if(0 == strcmp(func->types[i], "int")){
            cJSON_AddNumberToObject(params, func->params[i], va_arg(args, int));
        }else if (0 == strcmp(func->types[i], "double")){
            cJSON_AddNumberToObject(params, func->params[i], va_arg(args, double));
        }else if (0 == strcmp(func->types[i], "float")){
            cJSON_AddNumberToObject(params, func->params[i], va_arg(args, double));
        }else if (0 == strcmp(func->types[i], "char *")){
            cJSON_AddStringToObject(params, func->params[i], va_arg(args, char *));
        }else{
            assert(0);
        }
    }

    va_end(args);

    cJSON_AddItemToObject(root, "params", params);

    cJSON_AddNumberToObject(root, "callerid", zrpc_get_callerid());

    char *out = cJSON_Print(root);
    
    // cJSON_Delete(params);
    cJSON_Delete(root);

    return out;
}


char *zrpc_response_json_decode(char *json){// Parse json and get result

    cJSON *root = cJSON_Parse(json);
    if (root == NULL){
        return NULL;
    }

    cJSON *result = cJSON_GetObjectItem(root, "result");
    
    return cJSON_Print(result);
}



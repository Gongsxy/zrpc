#define _GNU_SOURCE


#include "zrpc.h"


#include <string.h>
#include <stdlib.h>
#include <stdio.h>



char *sayhello(char *msg, int length){
    char *request = zrpc_request_json_encode(2, msg, length);   // encode json
    char *response = zrpc_client_session(request);     // send request and recv response
    char *result = zrpc_response_json_decode(response);         // decode response and get result

    char *ret = strdup(result);

    zrpc_free(result);
    zrpc_free(response);
    zrpc_free(request);
   
    return ret;
}

char *zrpc_sayhello(char *msg, int length){

    int i = 0;
    for(i = 0; i < length / 2; i++){
        char tmp = msg[i];
        msg[i] = msg[length - i - 1];
        msg[length - i - 1] = tmp;
    }
    return msg;
}

char *zrpc_response_json_encode_sayhello(cJSON *params, struct zrpc_task *task){

    cJSON *cjson_msg = cJSON_GetObjectItem(params, "msg");
    cJSON *cjson_length = cJSON_GetObjectItem(params, "length");

    char *ret = zrpc_sayhello(cjson_msg->valuestring, cjson_length->valueint);

    cJSON *root = cJSON_CreateObject();
    cJSON_AddStringToObject(root, "method", task->method);
    cJSON_AddStringToObject(root, "result", ret);
    
    cJSON_AddNumberToObject(root, "callerid", task->callerid);

    char *out = cJSON_Print(root);
    cJSON_Delete(root);

    return out;
}




int add(int a, int b){
    char *request = zrpc_request_json_encode(2, a, b);   // encode json
    char *response = zrpc_client_session(request);     // send request and recv response
    char *result = zrpc_response_json_decode(response);    // decode response and get result
    
    int ret = atoi(result);
    

    zrpc_free(result);
    zrpc_free(response);
    zrpc_free(request);
   
    return ret;
}

int zrpc_add(int a, int b){
    return a + b;
}

char *zrpc_response_json_encode_add(cJSON *params, struct zrpc_task *task){

    cJSON *cjson_a = cJSON_GetObjectItem(params, "a");
    cJSON *cjson_b = cJSON_GetObjectItem(params, "b");

    int ret = zrpc_add(cjson_a->valueint, cjson_b->valueint);

    cJSON *root = cJSON_CreateObject();
    cJSON_AddStringToObject(root, "method", task->method);
    cJSON_AddNumberToObject(root, "result", ret);

    cJSON_AddNumberToObject(root, "callerid", task->callerid);

    char *out = cJSON_Print(root);
    cJSON_Delete(root);

    return out;
}




double sub(double a, double b){
    char *request = zrpc_request_json_encode(2, a, b);   // encode json
    char *response = zrpc_client_session(request);     // send request and recv response
    char *result = zrpc_response_json_decode(response);         // decode response and get result

    double ret = strtof(result, NULL);

    zrpc_free(result);
    zrpc_free(response);
    zrpc_free(request);
   
    return ret;
}

double zrpc_sub(double a, double b){
    return a - b;
}

char *zrpc_response_json_encode_sub(cJSON *params, struct zrpc_task *task){

    cJSON *cjson_a = cJSON_GetObjectItem(params, "a");
    cJSON *cjson_b = cJSON_GetObjectItem(params, "b");

    double ret = zrpc_sub(cjson_a->valuedouble, cjson_b->valuedouble);

    cJSON *root = cJSON_CreateObject();
    cJSON_AddStringToObject(root, "method", task->method);
    cJSON_AddNumberToObject(root, "result", ret);

    cJSON_AddNumberToObject(root, "callerid", task->callerid);

    char *out = cJSON_Print(root);
    cJSON_Delete(root);

    return out; 
}





int sum(int a, int b, int c){

    char *request = zrpc_request_json_encode(3, a, b, c);
    char *response = zrpc_client_session(request);
    char *result = zrpc_response_json_decode(response);

    int ret = atoi(result);

    zrpc_free(result);
    zrpc_free(response);
    zrpc_free(request);

    return ret;
}

int zrpc_sum(int a, int b, int c){
    return a + b + c;
}

char *zrpc_response_json_encode_sum(cJSON *params, struct zrpc_task *task){

    cJSON *cjson_a = cJSON_GetObjectItem(params, "a");
    cJSON *cjson_b = cJSON_GetObjectItem(params, "b");
    cJSON *cjson_c = cJSON_GetObjectItem(params, "c");

    int ret = zrpc_sum(cjson_a->valueint, cjson_b->valueint, cjson_c->valueint);

    cJSON *root = cJSON_CreateObject();
    cJSON_AddStringToObject(root, "method", task->method);
    cJSON_AddNumberToObject(root, "result", ret);

    cJSON_AddNumberToObject(root, "callerid", task->callerid);

    char *out = cJSON_Print(root);
    cJSON_Delete(root);

    return out;
}



int multiply(int a, int b){

}

char *zrpc_response_json_encode_multiply(cJSON *params, struct zrpc_task *task){

}

int zrpc_multiply(int a, int b){

}

/*
 *  Author : WangBoJing , email : 1989wangbojing@gmail.com
 * 
 *  Copyright Statement:
 *  --------------------
 *  This software is protected by Copyright and the information contained
 *  herein is confidential. The software may not be copied and the information
 *  contained herein may not be used or disclosed except with the written
 *  permission of Author. (C) 2017
 * 
 *

****       *****                                      *****
  ***        *                                       **    ***
  ***        *         *                            *       **
  * **       *         *                           **        **
  * **       *         *                          **          *
  *  **      *        **                          **          *
  *  **      *       ***                          **
  *   **     *    ***********    *****    *****  **                   ****
  *   **     *        **           **      **    **                 **    **
  *    **    *        **           **      *     **                 *      **
  *    **    *        **            *      *     **                **      **
  *     **   *        **            **     *     **                *        **
  *     **   *        **             *    *      **               **        **
  *      **  *        **             **   *      **               **        **
  *      **  *        **             **   *      **               **        **
  *       ** *        **              *  *       **               **        **
  *       ** *        **              ** *        **          *   **        **
  *        ***        **               * *        **          *   **        **
  *        ***        **     *         **          *         *     **      **
  *         **        **     *         **          **       *      **      **
  *         **         **   *          *            **     *        **    **
*****        *          ****           *              *****           ****
                                       *
                                      *
                                  *****
                                  ****



 *
 */
 

#include "nty_coroutine.h"
#include "zrpc.h"
#include "cJSON.h"



#include <arpa/inet.h>
#include <stdint.h>



#define MAX_CLIENT_NUM			1000000
/*
char *sayhello_request = "{         
        "method": "sayhello",   
        "param": {                
            "msg": "zrpc nb",  
            "length": 7           
        },                          
        "callerid": 12345        
}";
*/

char *sayhello_response = "{ \n \
        \"method\": \"sayhello\", \n \
        \"result\": \"bn cprz\", \n \
        \"callerid\": 12345 \n \
}";

char *add_response = "{ \n \
        \"method\": \"add\", \n \
        \"result\": 16, \n \
        \"callerid\": 12346 \n \
    }";

char *sub_response = "{ \n \
        \"method\": \"sub\", \n \
        \"result\": 3.3, \n \
        \"callerid\": 12347 \n \
}";

char *no_response = "{ \n \
        \"method\": \"no\", \n \
        \"result\": \"no found\", \n \
        \"callerid\": 12347 \n \
}"; 



static zrpc_callback_t g_callback = NULL;

void zrpc_set_callback(zrpc_callback_t callback) {
    g_callback = callback;
}


char *zrpc_process(char *json){// Parse json and return response

    cJSON *root = cJSON_Parse(json);
    if (root == NULL){
        return NULL;
    }

    cJSON *method = cJSON_GetObjectItem(root, "method");
    cJSON *params = cJSON_GetObjectItem(root, "params");
    cJSON *callerid = cJSON_GetObjectItem(root, "callerid");
#if 0

    struct zrpc_task *task = (struct zrpc_task *)zrpc_malloc(sizeof(struct zrpc_task));

    task->method = method->valuestring;
    task->callerid = callerid->valueint;

    if (strcmp(method->valuestring, "sayhello") == 0){
        return zrpc_response_json_encode_sayhello(params, task);
    }else if (strcmp(method->valuestring, "add") == 0){
        return zrpc_response_json_encode_add(params, task);
    }else if (strcmp(method->valuestring, "sub") == 0){
        return zrpc_response_json_encode_sub(params, task);
    }else if (strcmp(method->valuestring, "sum") == 0){
        return zrpc_response_json_encode_sum(params, task);
    }else{
        return no_response;
    }

#else

    if(!cJSON_IsString(method) || !cJSON_IsObject(params) || !cJSON_IsNumber(callerid)){
        cJSON_Delete(root);
        return NULL;
    }

    struct zrpc_func *func = zrpc_get_caller_table();

    char *response = NULL;

    while(func){
        if(0 == strcmp(method->valuestring, func->method)){

            if(func->handler == NULL){
                break;
            }

            struct zrpc_task task = {0};

            task.method = method->valuestring;
            task.callerid = callerid->valueint;
            
            response = func->handler(params, &task);

            break;
        }
        func = func->next;
    }
    cJSON_Delete(root);

    return response;

#endif
}


static void zrpc_response_free(char *response) {

    if (g_callback != NULL) {
        zrpc_free(response);
    } else {
        cJSON_free(response);
    }
}


void zprc_handle(void *arg) {// recv ,use zrpc_process, caculate header and send
	int fd = *(int *)arg;
	zrpc_free(arg);
	int ret = 0;

	while (1) {
		
		char header[ZRPC_HEADER_LENGTH] = {0};

        if (recv_all(fd, header, ZRPC_HEADER_LENGTH) < 0) break;

        // 2. 解析正文长度
        unsigned short length;

        memcpy(&length, header + 4, sizeof(length));

        if (length == 0) break;
        
        char *payload = zrpc_malloc((length + 1) * sizeof(char ));
        if (payload == NULL) break;

        if (recv_all(fd, payload, length) < 0) {
            zrpc_free(payload);
            break;
        }

        payload[length] = '\0';

        char *response = NULL;
        if (g_callback != NULL){
            response = g_callback(payload);
        }else{
            response = zrpc_process(payload);
        }

        zrpc_free(payload);

        if (response == NULL) break;

        char *resheader = zrpc_header_encode(response);
        if (resheader == NULL) {
            zrpc_response_free(response);
            break;
        }

        int ret = send_all(fd, resheader, ZRPC_HEADER_LENGTH);

        if (ret == 0) {
            ret = send_all(fd, response, strlen(response));
        }

        // 8. 释放资源
        zrpc_free(resheader);
        zrpc_response_free(response);

        if (ret < 0) break;
    }
	close(fd);
}


void zprc_listen(void *arg) {

	unsigned short port = *(unsigned short *)arg;

	int fd = socket(AF_INET, SOCK_STREAM, 0);
	if (fd < 0) return ;

	struct sockaddr_in local, remote;
	local.sin_family = AF_INET;
	local.sin_port = htons(port);
	local.sin_addr.s_addr = INADDR_ANY;
	bind(fd, (struct sockaddr*)&local, sizeof(struct sockaddr_in));

	listen(fd, 20);
	printf("listen port : %d\n", port);

	while (1) {
		socklen_t len = sizeof(struct sockaddr_in);
		int cli_fd = accept(fd, (struct sockaddr*)&remote, &len);

		nty_coroutine *read_co;
		int *arg = zrpc_malloc(sizeof(int));
		*arg = cli_fd;
		nty_coroutine_create(&read_co, zprc_handle, arg);

	}
	
}


#ifndef ZRPC_BUILD_LIB

int main(int argc, char *argv[]) {

    if(argc != 2) return -1;

    if(zrpc_load_register(argv[1]) != 0) {
        return -1;
    }

    return zrpc_server_start(zrpc_server_port);
}

#endif
/*
int main(int argc, char *argv[]) {

    if (argc != 2) return 0;

    if (zrpc_load_register(argv[1]) != 0) {
        printf("加载配置文件失败\n");
        return -1;
    }

	nty_coroutine *co = NULL;

	int i = 0;
	unsigned short base_port = zrpc_server_port;
	nty_coroutine_create(&co, zprc_listen, &base_port);

	nty_schedule_run(); //run

	return 0;
}
    */

int zrpc_server_start(unsigned short port) {

    if(port == 0) return -1;
    if (g_callback == NULL && zrpc_get_caller_table() == NULL) {

        printf("No RPC handler registered\n");

        return -1;
    }

	nty_coroutine *co = NULL;

	nty_coroutine_create(&co, zprc_listen, &port);

	nty_schedule_run(); //run

	return 0;
}




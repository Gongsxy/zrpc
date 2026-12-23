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



#define MAX_CLIENT_NUM			1000000
#define TIME_SUB_MS(tv1, tv2)  ((tv1.tv_sec - tv2.tv_sec) * 1000 + (tv1.tv_usec - tv2.tv_usec) / 1000)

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

    struct zrpc_func *func = zrpc_get_caller_table();
    while(func){
        if(0 == strcmp(method->valuestring, func->method)){
            
            struct zrpc_task *task = (struct zrpc_task *)zrpc_malloc(sizeof(struct zrpc_task));

            task->method = method->valuestring;
            task->callerid = callerid->valueint;

            char *response = func->handler(params, task);

            return response;
        }
        func = func->next;
    }

#endif
}

void zprc_handle(void *arg) {// recv ,use zrpc_process, caculate header and send
	int fd = *(int *)arg;
	zrpc_free(arg);
	int ret = 0;

	while (1) {
		
		char header[ZRPC_HEADER_LENGTH] = {0};

        int ret = recv(fd, header, ZRPC_HEADER_LENGTH, 0);
        if(ret == 0){
            close(fd);
            break;
        }

        unsigned int crc32 = *(unsigned int *)header;
        unsigned short length = *(unsigned short *)(header + 4);
        
        char *payload = zrpc_malloc((length + 1) * sizeof(char *));
        if (!payload) continue;
        memset(payload, 0, (length + 1) * sizeof(char *));


        ret = recv(fd, payload, length, 0);
        assert(ret == length);

        char *response = zrpc_process(payload);

        char *resheader = zrpc_header_encode(response);
        ret = send(fd, resheader, ZRPC_HEADER_LENGTH, 0);
        ret = send(fd, response, strlen(response), 0);

        zrpc_free(resheader);
        zrpc_free(payload);
	}   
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



int main(int argc, char *argv[]) {

    if (argc != 2) return 0;

    zrpc_load_register(argv[1]);

	nty_coroutine *co = NULL;

	int i = 0;
	unsigned short base_port = 9096;
	nty_coroutine_create(&co, zprc_listen, &base_port);

	nty_schedule_run(); //run

	return 0;
}




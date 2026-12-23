#include <stdio.h>
#include "zrpc.h"

int zrpc_load_register_produce(char *filename);

int main(int argc, char *argv[]){

    if(argc != 2){
        return -1;
    }

    int ret = zrpc_load_register_produce(argv[1]);

    if(ret != 0){
        printf("generate failed\n");
        return -1;
    }

    printf("generate success\n");

    return 0;
}
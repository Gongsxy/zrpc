

#include <stdio.h>

#include "zrpc.h"
#include "zrpc_method.h"

/*
char *sayhello_request = "{         \n \
        \"method\": \"sayhello\",   \n \
        \"param\": {                \n \
            \"msg\": \"zrpc nb\",   \n \
            \"length\": 7           \n \
        },                          \n \
        \"callerid\": 12345         \n \
}";

char *add_request = "{          \n \
        \"method\": \"add\",    \n \
        \"param\": {            \n \
            \"a\": 10,          \n \
            \"b\": 7            \n \
        },                      \n \
        \"callerid\": 12346     \n \
}";

char *sub_request = "{          \n \
        \"method\": \"sub\",    \n \
        \"param\": {            \n \
            \"a\": 6.7,         \n \
            \"b\": 3.4          \n \
        },                      \n \
        \"callerid\": 12347     \n \
}";

char *mud_request = "{          \n \
        \"method\": \"sub\",    \n \
        \"param\": {            \n \
            \"a\": 2.4,         \n \
            \"b\": 3.6          \n \
        },                      \n \
        \"callerid\": 12348     \n \
}";

char *response = "{ \n \
        \"method\": \"sayhello\", \n \
        \"result\": \"bn cprz\", \n \
        \"callerid\": 12345 \n \
}";
*/


int main(int argc, char *argv[]) {
    if (argc != 2) return 0;

    zrpc_load_register(argv[1]);

    printf("%s\n", sayhello("abcdefghijklmnopqrstuvwxyz", 26));

    printf("%d\n", add(405, 205));

    printf("%f\n", sub(3.516, 2.358));

    printf("%d\n", sum(46, 23, 78));


    return 0;

}
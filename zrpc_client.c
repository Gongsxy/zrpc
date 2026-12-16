
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <arpa/inet.h>
#include <unistd.h>
#include <assert.h>

#define ZRPC_HEADER_LENGTH  6
#define ZRPC_CRC32_TABLE_LENGTH 256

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

static unsigned int calc_crc32(const unsigned char* data, size_t length) {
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

char *zrpc_header_encode(char *request){

    char *header = malloc(ZRPC_HEADER_LENGTH);

    unsigned int crc32 = calc_crc32(request, strlen(request));
    *(unsigned int *)header = crc32;
    *(unsigned short *)(header + 4) = (unsigned short)strlen(request);

    return header;
}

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

char *response = "{ \n \
        \"method\": \"sayhello\", \n \
        \"result\": \"bn cprz\", \n \
        \"callerid\": 12345 \n \
    }";
    

int main(){

    const char *ip = "192.168.159.137";
    unsigned short port = 9096;

    int connfd = connect_tcpserver(ip, port);

    char *header = zrpc_header_encode(add_request);
    int sent = send(connfd, header, ZRPC_HEADER_LENGTH, 0);

    sent = send(connfd, add_request, strlen(add_request), 0);
    printf("request: %s\n", add_request);

    free(header);

    // recv
    char resheader[ZRPC_HEADER_LENGTH] = {0};

        int ret = recv(connfd, resheader, ZRPC_HEADER_LENGTH, 0);
        assert(ret == ZRPC_HEADER_LENGTH) ;

        unsigned int crc32 = *(unsigned int *)resheader;
        unsigned short length = *(unsigned short *)(resheader + 4);

        char *payload = malloc((length + 1) * sizeof(char *));
        if (!payload) return 0;
        memset(payload, 0, (length + 1) * sizeof(char *));


        ret = recv(connfd, payload, length, 0);
        assert(ret == length);
    


    printf("response: %s\n", payload);

    close(connfd);

    free(payload);
}
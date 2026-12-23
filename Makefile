
server:
	gcc -o zrpc_server zrpc_server.c zrpc.c cJSON.c -I ./NtyCo/core/ -L ./NtyCo/ -lntyco -lpthread -ldl

client:
	gcc -o zrpc_client zrpc_client.c zrpc.c cJSON.c zrpc_method.c -rdynamic -ldl
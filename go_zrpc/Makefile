.PHONY: build run
build:
	gcc -O0 -g -fno-omit-frame-pointer -fPIC -shared -o libzrpc_client.so ../zrpc.c ../zrpc_method.c ../cJSON.c -ldl -lm
	CGO_ENABLED=1 go build -o go_client .

run: build
	cd .. && LD_LIBRARY_PATH="$$PWD/go_zrpc$${LD_LIBRARY_PATH:+:$$LD_LIBRARY_PATH}" ./go_zrpc/go_client

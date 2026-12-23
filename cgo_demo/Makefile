.PHONY: build run
build:
	gcc -O0 -g -fno-omit-frame-pointer -fPIC -shared -o libzrpc_client.so ../zrpc.c ../zrpc_method.c ../cJSON.c -ldl -lm
	CGO_ENABLED=1 go build -o go_client main.go

run: build
	cd .. && LD_LIBRARY_PATH="$$PWD/cgo_demo$${LD_LIBRARY_PATH:+:$$LD_LIBRARY_PATH}" ./cgo_demo/go_client

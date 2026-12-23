package main

import (
	"fmt"
	"log"

	"example.com/go_zrpc/zrpc"
)

func main() {
	if err := zrpc.Init("register.json"); err != nil {
		log.Fatal(err)
	}

	result, err := zrpc.Add(4, 5)
	if err != nil {
		log.Fatal(err)
	}
	fmt.Printf("RPC add(4, 5) = %d\n", result)
	if result != 9 {
		log.Fatal("服务端返回值与预期不符")
	}
}

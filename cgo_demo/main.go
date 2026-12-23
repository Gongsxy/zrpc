package main

/*
#cgo CFLAGS: -I${SRCDIR}/..
#cgo LDFLAGS: -L${SRCDIR} -lzrpc_client
#include <stdlib.h>
#include "zrpc.h"
#include "zrpc_method.h"
*/
import "C"

import (
	"fmt"
	"os"
	"unsafe"
)

func main() {
	// 从 zrpc 项目根目录运行，让 C 代码能找到 register.json 和动态库。
	if _, err := os.Stat("register.json"); err != nil {
		fmt.Fprintln(os.Stderr, err)
		os.Exit(1)
	}
	path := C.CString("register.json")
	status := C.zrpc_load_register(path)
	C.free(unsafe.Pointer(path))
	if status != 0 {
		fmt.Fprintln(os.Stderr, "zrpc_load_register failed")
		os.Exit(1)
	}

	// add 发起网络请求，zrpc_add 只做本地计算。
	sum := int(C.add(C.int(4), C.int(5)))
	fmt.Printf("RPC add(4, 5) = %d\n", sum)
	if sum != 9 {
		os.Exit(1)
	}
}

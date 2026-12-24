// Package zrpc 封装项目原有的 C 客户端。一个进程使用一份注册表。
package zrpc

/*
#cgo CFLAGS: -I${SRCDIR}/../..
#cgo LDFLAGS: -L${SRCDIR}/.. -lzrpc_client
#include <stdlib.h>
#include "zrpc.h"
#include "zrpc_method.h"
*/
import "C"

import (
	"encoding/json"
	"errors"
	"os"
	"sync"
	"unsafe"
)

// C 端的注册链表和 callerid 都是全局变量，示例把调用串行化。
var mu sync.Mutex
var ready bool

// CallJSON 发送完整的 zrpc 请求，返回完整的 JSON 响应。
// 调用前先 Init。旧 C 服务端要求方法已经注册，参数与处理函数匹配。
func CallJSON(request string) (string, error) {
	if len(request) > 65535 || !json.Valid([]byte(request)) {
		return "", errors.New("请求必须是最多 65535 字节的 JSON")
	}
	var envelope struct {
		Method   string
		Params   map[string]json.RawMessage
		CallerID *int32
	}
	if json.Unmarshal([]byte(request), &envelope) != nil ||
		envelope.Method == "" || envelope.Params == nil || envelope.CallerID == nil {
		return "", errors.New("请求需要 method、params 对象和整数 callerid")
	}

	mu.Lock()
	defer mu.Unlock()
	if !ready {
		return "", errors.New("请先调用 zrpc.Init")
	}
	input := C.CString(request)
	defer C.free(unsafe.Pointer(input))
	output := C.zrpc_client_session(input)
	if output == nil {
		return "", errors.New("zrpc 连接或收发失败")
	}
	defer C.zrpc_free(unsafe.Pointer(output))
	response := C.GoString(output)
	if !json.Valid([]byte(response)) {
		return "", errors.New("zrpc 响应不是有效 JSON")
	}
	return response, nil
}

// Init 在程序启动时调用一次，传入项目的 register.json。
func Init(filename string) error {
	mu.Lock()
	defer mu.Unlock()
	if ready {
		return errors.New("zrpc 已经初始化")
	}
	if _, err := os.Stat(filename); err != nil {
		return err
	}

	// Go 字符串转成以零结尾的 C 字符串。C 端加载后不再使用文件名。
	path := C.CString(filename)
	defer C.free(unsafe.Pointer(path))
	if C.zrpc_load_register(path) != 0 {
		return errors.New("加载 zrpc 注册表失败")
	}
	ready = true
	return nil
}

// Add 调用 zrpc_method.c 的客户端代理 add。当前 C 接口没有网络错误返回值。
func Add(a, b int32) (int32, error) {
	mu.Lock()
	defer mu.Unlock()
	if !ready {
		return 0, errors.New("请先调用 zrpc.Init")
	}
	// C.add 负责发送 TCP 请求。C.zrpc_add 只在本地计算。
	result := C.add(C.int(a), C.int(b))
	return int32(result), nil
}

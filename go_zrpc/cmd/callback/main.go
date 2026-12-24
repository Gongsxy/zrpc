package main

/*
#include <stdlib.h>
char *dispatch_json(char *request);
*/
import "C"

import (
	"encoding/json"
	"fmt"
	"unsafe"
)

func main() {
	request := `{"method":"add","params":{"a":4,"b":5},"callerid":1}`
	fmt.Println("1. Go 发出请求", request)

	// Go → C。C.CString 分配一份 C 内存，调用结束后由这里释放。
	input := C.CString(request)
	defer C.free(unsafe.Pointer(input))
	output := C.dispatch_json(input)
	if output == nil {
		fmt.Println("没有收到响应")
		return
	}
	defer C.free(unsafe.Pointer(output))
	fmt.Println("4. Go 收到响应", C.GoString(output))
}

//export GoZrpcHandler
func GoZrpcHandler(input *C.char) *C.char {
	// C → Go。C.GoString 复制请求，input 仍归调用方所有。
	fmt.Println("3. Go 回调开始处理请求")
	var req struct {
		Method   string
		Params   struct{ A, B *int32 }
		CallerID int64
	}
	if err := json.Unmarshal([]byte(C.GoString(input)), &req); err != nil {
		return C.CString(`{"error":"invalid JSON"}`)
	}
	if req.Method != "add" || req.Params.A == nil || req.Params.B == nil {
		return C.CString(`{"error":"expected add with a and b"}`)
	}
	sum := int64(*req.Params.A) + int64(*req.Params.B)
	// 返回新分配的 C 字符串，交给最终接收者释放。
	return C.CString(fmt.Sprintf(`{"method":"add","result":%d,"callerid":%d}`, sum, req.CallerID))
}

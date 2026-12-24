#include <stdio.h>
#include "_cgo_export.h"  // cgo 根据 //export 自动生成 GoZrpcHandler 的声明

char *dispatch_json(char *request) {
    puts("2. C 收到请求，调用 GoZrpcHandler");
    fflush(stdout);
    return GoZrpcHandler(request);
}

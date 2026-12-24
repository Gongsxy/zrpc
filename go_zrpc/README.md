# 用 Go 调用已有的 C 版 zrpc

## 先看 Go 和 C 怎样互相调用

在 Ubuntu 安装 Go 1.20 或更新版本和 GCC 后，从仓库根目录执行

```sh
cd go_zrpc
CGO_ENABLED=1 go run ./cmd/callback
```

这个示例不联网。按输出顺序读 cmd/callback/main.go 的 main、bridge.c 的 dispatch_json、main.go 的 GoZrpcHandler，最后回到 main。预期结果为 9。用包目录运行才能一起编译 bridge.c。这个示例还没有接入独立的 C 服务端。

## 通过 TCP 调用现有 C 服务端

在 Ubuntu 的 zrpc 项目根目录打开两个终端。需要 Go 1.20 或更新版本、GCC 和 Make，使用项目现有的服务端和 libzrpc_method.so。

终端一启动服务端。如果服务已经在运行，无需重复启动。

```sh
cd /home/samba/zrpc
./zrpc_server register.json
```

终端二构建动态库和 Go 程序，再发出一次请求。

```sh
cd /home/samba/zrpc
make -C go_zrpc run
```

预期看到 `RPC add(4, 5) = 9`。想观察网络调用，可在安装了 strace 的 Ubuntu 上执行以下命令。输出中应该有连接 9096 端口的 connect 调用。

```sh
LD_LIBRARY_PATH="$PWD/go_zrpc" strace -f -e trace=connect ./go_zrpc/go_client
```

## 对照源码

1. main.go 调用 zrpc.Init。zrpc/client.go 将配置路径转换为 C 字符串，再调用 zrpc.c 的 zrpc_load_register 建立注册链表。
2. Go 的 zrpc.Add 将 int32 转成 C.int，调用 zrpc_method.c 的 add。这里没有在 Go 中做加法。
3. add 编码请求并调用 zrpc_client_session，服务端调用 zrpc_add 计算结果。客户端解码后，Go 把返回的 C.int 转回 int32。
4. Makefile 把三个 C 文件编译成 libzrpc_client.so。cgo 编译时通过 -I 查头文件、链接时通过 -L 和 -l 找库。运行时 Makefile 设置 LD_LIBRARY_PATH 并切回项目根目录，保留 C 程序原来的相对路径。

## 使用范围

仅用已验证的 register.json 和小整数做学习实验。C 客户端从 register.json 读取 remote 和 port。原有 Add 依赖返回地址和 dladdr 查找函数名，因此示例保留栈帧并关闭优化。

也可以在 main.go 的 Init 成功后调用通用接口，直接发送完整请求。

```go
reply, err := zrpc.CallJSON(`{"method":"add","params":{"a":4,"b":5},"callerid":1}`)
if err != nil {
    log.Fatal(err)
}
fmt.Println(reply)
```

CallJSON 会把 C 收发失败返回的空指针转换成 Go 错误。原有 Add 仍可能在断网时崩溃。现有 C 服务端缺少方法和参数检查，请只调用已实现的方法并传入匹配的参数。这个示例尚未接入 AI-Chat。

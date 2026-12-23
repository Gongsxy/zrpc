# 用 Go 调用已有的 C 版 zrpc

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

仅用已验证的 register.json 和小整数做学习实验。C 客户端当前固定连接 192.168.159.137:9096，修改 JSON 不会改变目的地址。C 端依赖返回地址和 dladdr 查找函数名，因此示例保留栈帧并关闭优化。

Go 返回的 error 只能覆盖初始化状态、路径检查及 C 注册函数报告的错误。当前 C 层对收包使用 assert，断网或短读可能终止整个进程。这个示例尚未接入 AI-Chat。

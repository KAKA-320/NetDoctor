# NetDoctor

NetDoctor 是一个用 C++17 编写的命令行网络诊断工具。它先把主机名解析为 IPv4 地址，再按需连接指定的 TCP 端口。你可以在终端查看各阶段的结果和耗时，也可以把同一次诊断保存为文本报告。

如果本地服务访问失败，先运行下面两条命令。把 8080 换成你的服务实际监听的端口。

```powershell
.\build\release\NetDoctor.exe localhost
.\build\release\NetDoctor.exe localhost --port 8080
```

第一条只检查地址解析。如果第一条成功、第二条提示 `Connection refused`，可以先检查服务是否启动、端口是否正确，以及服务是否监听报告中的 IPv4 地址。

## 在 Windows 上构建

准备 Git、CMake、支持 C++17 的 MinGW-w64 和 `mingw32-make`。项目要求 CMake 3.16 或更新版本，以下命令在 CMake 3.30.5 上验证。使用 Qt Creator 附带的 MinGW 即可，不依赖 Qt 库。

从零开始时，先克隆仓库。已有本地副本可以直接在仓库根目录操作。

```powershell
git clone https://github.com/KAKA-320/NetDoctor.git
cd NetDoctor
```

如果 PowerShell 找不到构建工具，可以按实际安装位置调整下面的路径。这个设置只影响当前终端。

```powershell
$env:Path = "C:\Qt\Tools\mingw1310_64\bin;C:\Qt\Tools\CMake_64\bin;$env:Path"
```

构建 Release 版本并运行测试。测试使用本机回环地址和系统分配的端口，无需准备外部服务。

```powershell
cmake -S . -B build/release -G "MinGW Makefiles" -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=ON
cmake --build build/release --parallel
ctest --test-dir build/release --output-on-failure
.\build\release\NetDoctor.exe --help
```

如果使用的 CTest 没有 `--test-dir` 选项，进入 `build/release` 目录执行 `ctest --output-on-failure`。使用 MSYS2 UCRT64 和 Ninja 的构建步骤见[贡献指南](CONTRIBUTING.md)。

## 运行与保存报告

```text
NetDoctor <hostname> [--port <port> [--timeout-ms <ms>]] [--output <file>]
NetDoctor --help
NetDoctor -h
```

| 参数 | 用法 |
| --- | --- |
| `<hostname>` | 主机名或 IPv4 地址，例如 `localhost`、`127.0.0.1`。省略网址协议、路径和端口。 |
| `--port` | 指定 1–65535 的端口，尝试建立一次 TCP 连接。省略时只解析地址。 |
| `--timeout-ms` | TCP 等待时间，单位为毫秒，默认 3000。须与 `--port` 一起使用，值为正整数。 |
| `--output` | 在已有目录中创建一个新文本文件。相对路径从当前工作目录计算，含空格的路径需加引号。 |

例如，在 PowerShell 中把报告写入构建目录，使用时间戳区分多次运行。

```powershell
$file = ".\build\report-$(Get-Date -Format yyyyMMdd-HHmmss-fff).txt"
.\build\release\NetDoctor.exe localhost --port 8080 --timeout-ms 5000 --output $file
$LASTEXITCODE
Get-Content -LiteralPath $file
```

诊断失败时也会尝试保存报告。文件已存在或父目录不存在时，程序会保留终端输出、提示保存失败并返回 4。请更换文件名或选择已有的可写目录。

## 读懂结果

下面是一次本机测试的实际输出。测试端口已绑定但没有监听，因此系统拒绝了连接。

```text
NetDoctor v0.1
Target: localhost
Started: 2026-12-20T04:03:22Z

[PASS] DNS Resolution (IPv4)
IPv4: 127.0.0.1
Resolution time: 3.422 ms
[FAIL] TCP Connection (port 59743): Connection refused (10061)
Connection time: 2032.733 ms
```

- `Started` 是 UTC 开始时间。解析耗时包含系统解析器的处理时间，结果可能来自缓存或 hosts 文件。
- `[SKIP]` 表示已请求 TCP 检测，但解析失败，没有可连接的 IPv4 地址。
- `Timed out` 表示在等待时间内未能确认连接成功。系统调度会影响实际耗时，`--timeout-ms` 只控制 TCP 阶段。
- TCP 成功表示握手完成。应用层的 HTTP 响应、TLS 证书和服务内容需要单独验证。

| 退出码 | 含义 |
| --- | --- |
| 0 | 请求的检测全部通过，或成功显示帮助 |
| 1 | 参数错误 |
| 2 | IPv4 解析失败 |
| 3 | TCP 连接失败，或当前平台不支持 TCP 检测 |
| 4 | 创建或写入报告失败，优先于检测结果的退出码 |

成功报告写入标准输出，失败报告写入标准错误。脚本可以读取 PowerShell 的 `$LASTEXITCODE` 或 CMD 的 `%ERRORLEVEL%`。

## 支持范围与贡献

当前版本只使用系统返回的首个 IPv4 地址。TCP 检测依赖 Windows Winsock2，其他平台保留地址解析和报告代码路径。当前验证环境为 Windows。

- [TCP 模块与报告接口说明（英文）](TCP.md)
- [贡献指南与测试方法](CONTRIBUTING.md)
- [查看或提交 Issue](https://github.com/KAKA-320/NetDoctor/issues)

# 参与 NetDoctor 开发

欢迎提交可复现的问题、测试用例、文档改进和代码。首次运行项目时，请先按 [README](README.md) 构建并执行一次 `NetDoctor.exe localhost`。

## 报告问题

先在 [Issues](https://github.com/KAKA-320/NetDoctor/issues) 里搜索相同现象。遇到崩溃或测试失败时，请尽量提供以下信息。

- **环境**　操作系统、编译器及版本、MinGW 发行版、CMake 版本、构建类型和 `git rev-parse --short HEAD` 的输出。
- **复现步骤**　最小命令、目标服务是否监听、预期结果与实际输出。偶发问题请记录复现次数和总次数。
- **证据**　退出码、失败的测试名，以及相关的标准输出或标准错误。公开前请隐去内网主机名、私人地址和个人目录。

如果有功能提议，可以先说明用户需要解决的问题、建议的命令行用法和预期输出。较大的接口改动适合先在 Issue 里讨论，尤其是多个模块共用的 `DiagnosticResult`。

## 从分支开始

有仓库写权限时，在工作区干净的情况下从最新的 `main` 创建分支。下面以补充命令行测试为例。

```powershell
git switch main
git pull --ff-only origin main
git switch -c test/cli-exit-codes
```

通过 Fork 贡献时，克隆自己的副本，把原仓库配置为 `upstream`。已有该远程时跳过第一行。

```powershell
git remote add upstream https://github.com/KAKA-320/NetDoctor.git
git fetch upstream
git switch -c test/cli-exit-codes upstream/main
```

## 选择修改位置

| 要改的行为 | 入口 | 相关测试 |
| --- | --- | --- |
| 命令行参数、帮助和退出码 | [cli.cpp](cli.cpp)、[main.cpp](main.cpp) | [cli.cmake](tests/cli.cmake) |
| IPv4 地址解析、计时与错误 | [dns.cpp](dns.cpp) | [dns_test.cpp](tests/dns_test.cpp) |
| TCP 状态、连接超时 | [tcp.cpp](tcp.cpp) | [tcp_test.cpp](tests/tcp_test.cpp) |
| DNS 与 TCP 的执行顺序及结果 | [diagnostics.h](diagnostics.h)、[diagnostics.cpp](diagnostics.cpp) | [tcp_test.cpp](tests/tcp_test.cpp)、[cli.cmake](tests/cli.cmake) |
| 报告格式、文件写入 | [report.cpp](report.cpp) | [report_test.cpp](tests/report_test.cpp)、[report.cmake](tests/report.cmake) |

沿用现有 C++17 风格。网络模块返回结构化结果，由 `runDiagnostics` 汇总，`formatReport` 负责格式化。终端和文件应使用同一份报告，保存时避免再次发起网络请求。

修改代码时请特别留意以下行为。

- 没有指定端口时只做 DNS 解析。DNS 失败时跳过已请求的 TCP 检测。
- 连接被拒绝和超时应能区分。测试使用回环地址和系统分配的端口，避免依赖公网或固定服务。
- 报告只能新建，已有文件应保持原样。Windows 的不同 C 运行库对 `fopen` 的 `x` 模式支持有差异，修改文件写入逻辑时请验证新建和拒绝覆盖两种情况。

## 构建与测试

在仓库根目录使用 PowerShell。每种编译器、生成器和构建类型使用独立目录，以免复用其他工具链的 CMake 缓存。测试通过 [CMakeLists.txt](CMakeLists.txt) 注册，新增用例时确认 `ctest -N` 能列出它。

### Qt MinGW 与 MinGW Makefiles

先按 README 配置 MinGW 和 CMake 的路径。下面的命令将编译器警告视为错误，方便复查代码改动。

```powershell
cmake -S . -B build/qt-debug -G "MinGW Makefiles" -DCMAKE_BUILD_TYPE=Debug -DBUILD_TESTING=ON "-DCMAKE_CXX_FLAGS=-Wall -Wextra -Wpedantic -Werror"
cmake --build build/qt-debug --parallel
ctest --test-dir build/qt-debug --output-on-failure
```

### MSYS2 UCRT64 与 Ninja

在新的 PowerShell 窗口中按安装位置设置路径。下面使用 MSYS2 的 GCC 和 Qt 工具目录中的 CMake、Ninja。

```powershell
$env:Path = "C:\msys64\ucrt64\bin;C:\Qt\Tools\CMake_64\bin;C:\Qt\Tools\Ninja;$env:Path"
cmake -S . -B build/ucrt-release -G Ninja -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=ON "-DCMAKE_CXX_FLAGS=-Wall -Wextra -Wpedantic -Werror"
cmake --build build/ucrt-release --parallel
ctest --test-dir build/ucrt-release --output-on-failure
```

验证另一种构建类型时，同时替换构建目录和 `CMAKE_BUILD_TYPE`。如果运行时找不到 MinGW DLL，请检查当前编译器的 `bin` 目录是否在 `PATH` 前面。

### 针对性复测

以下命令用 Qt Debug 目录举例。`tcp_short_wait` 在不同系统上可能超时，也可能立即收到拒绝。查看详细日志中的 `short_wait` 或 `immediate_refusal` 再判断覆盖了哪条路径。

```powershell
ctest --test-dir build/qt-debug -R "^report_" --output-on-failure
ctest --test-dir build/qt-debug -R "^tcp_short_wait$" -V
```

改动命令行或诊断流程时，建议额外启动完整程序。下面的示例只在本机回环地址上临时监听，退出时释放端口。

```powershell
$app = ".\build\qt-debug\NetDoctor.exe"
$listener = [System.Net.Sockets.TcpListener]::new([System.Net.IPAddress]::Loopback, 0)
try {
    $listener.Start()
    $port = $listener.LocalEndpoint.Port
    & $app localhost --port $port
    if ($LASTEXITCODE -ne 0) { throw "TCP check failed" }
} finally {
    $listener.Stop()
}
```

成功时应看到 `[PASS] TCP Connection` 和退出码 0。复测失败路径时，可参考 `tests/tcp_test.cpp`，让本机端口保持绑定但不监听，检查错误输出和退出码 3。测试保存功能时，核对文件与终端内容，并用相同文件名再运行一次，确认退出码为 4 且原文件未变化。

## 提交和审查

1. 用 `git status --short` 和 `git diff` 检查改动。暂存相关文件后运行 `git diff --cached --check`，避免提交构建目录、诊断报告或 IDE 私有配置。
2. 使用简短的提交说明，例如 `test: verify CLI exit codes`。用 `git push -u origin HEAD` 推送当前分支。
3. 向 `KAKA-320/NetDoctor` 的 `main` 提交 [Pull Request](https://github.com/KAKA-320/NetDoctor/pulls)。说明改动解决的问题、复测命令和结果，并注明尚未验证的平台。
4. 若合并后能完成对应 Issue，在 PR 正文写 `Closes #编号`，用实际数字替换编号。存在前置 PR 时标明依赖和合并顺序。
5. 邀请熟悉相关模块的同学审查。在同一分支补充修改，回复复测结果。合并前检查目标分支、冲突和未解决的审查意见。

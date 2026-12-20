# TCP connectivity check (Windows)

## Command line

```powershell
NetDoctor localhost
NetDoctor localhost --port 8080
NetDoctor localhost --port 8080 --timeout-ms 5000
```

The first command only resolves the host. With `--port`, NetDoctor tries one
TCP connection to the first IPv4 address returned by the resolver. Use a port
where you have a local service listening to see a successful connection.
The timeout applies only to TCP. If resolution fails, the output shows
`[SKIP]` for the requested TCP check. A successful connection confirms a TCP
handshake only.

| Exit code | Meaning |
| --- | --- |
| 0 | All requested checks passed, or help was displayed |
| 1 | Invalid arguments |
| 2 | IPv4 resolution failed |
| 3 | TCP failed or is unavailable on this platform |

## Report integration

`runDiagnostics` in `diagnostics.h` returns a `DiagnosticResult`. Pass this
object by const reference to the formatter and file writer. Use `startedAt`
for the diagnostic time, `request.host` for the target, and `dnsResult` for
the IPv4 address, optional elapsed duration and error. DNS time is in
milliseconds via `dnsResult.elapsed->count()` when present.

If `request.port` is empty, omit TCP. If the port is set but `tcpResult` is
empty, show a skipped check. Otherwise use `tcpResult->status` to decide
pass or fail. The CLI currently formats this snapshot in `printDiagnostics`.
Tests for the report can create snapshots directly, for example:

```cpp
DiagnosticResult sample{};
sample.startedAt = std::chrono::system_clock::now();
sample.request = {"localhost", 8080, 3000};
sample.dnsResult.ipv4 = "127.0.0.1";
sample.dnsResult.elapsed = std::chrono::milliseconds{2};
sample.tcpResult = TcpResult{TcpStatus::Refused, 2050.0, 10061};
```

## TCP module

Link the CMake target `netdoctor_tcp` and include `tcp.h`. Call
`TcpResult result = checkTcp(ipv4, port, timeoutMs);` once per request.
Supply an already resolved dotted IPv4 address, a port from 1 through 65535
and a positive timeout in milliseconds (default 3000). The module does not
perform DNS resolution or print output.

Check `result.status` first. Connected means the handshake completed.
Refused means Winsock reported a refusal. Timeout means the deadline expired
or Winsock reported a timeout. InvalidArgument covers malformed input.
NetworkError covers other socket errors. The diagnostic runner returns
Unsupported on platforms without the Windows TCP module. The native errorCode is zero if no
OS error was reported, including when the local wait expires. elapsedMs measures
the connect attempt using a monotonic clock, excluding initial setup. A short
wait can overrun its budget due to scheduling.

## Local tests

From an ASCII checkout path with MinGW and CMake on PATH, run:

```powershell
cmake -S . -B build -G "MinGW Makefiles" -DCMAKE_BUILD_TYPE=Debug
cmake --build build
ctest --test-dir build -V
```

The tests use loopback and OS-assigned ports. The refusal case binds a socket
without listening. The 1 ms case accepts immediate refusal if it arrives first.
Check the verbose log for short_wait versus immediate_refusal before claiming
the timeout path ran. No external host is needed.

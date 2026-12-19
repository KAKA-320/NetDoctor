# TCP connectivity check (Windows)

Link the CMake target `netdoctor_tcp` and include `tcp.h`. Call
`TcpResult result = checkTcp(ipv4, port, timeoutMs);` once per request.
Supply an already resolved dotted IPv4 address, a port from 1 through 65535
and a positive timeout in milliseconds (default 3000). The module does not
perform DNS resolution or print output. The CLI is not wired to this API yet.

Check `result.status` first. Connected means the handshake completed.
Refused means Winsock reported a refusal. Timeout means the deadline expired
or Winsock reported a timeout. InvalidArgument covers malformed input.
NetworkError covers other socket errors. The native errorCode is zero if no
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

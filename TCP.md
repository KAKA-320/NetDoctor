# TCP connectivity check (Windows)

## Command line

```powershell
NetDoctor localhost
NetDoctor localhost --port 8080
NetDoctor localhost --port 8080 --timeout-ms 5000
NetDoctor localhost --output dns.txt
NetDoctor localhost --port 8080 --output "connection report.txt"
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
| 4 | Could not create or finish writing the requested report |

## Saving a diagnostic report

Add `--output <file>` to any diagnostic command to save the same text shown
in the terminal. A report is useful even when a check fails. Use a new name
in an existing directory. Relative paths start in the current working directory.
Existing files are never overwritten. Without this option no file is created.

For example, this Windows report shows a successful lookup and a refused connection:

```text
NetDoctor v0.1
Target: localhost
Started: 2026-12-19T15:00:00Z

[PASS] DNS Resolution (IPv4)
IPv4: 127.0.0.1
Resolution time: 2.000 ms
[FAIL] TCP Connection (port 8080): Connection refused (10061)
Connection time: 2050.000 ms
```

`Started` is the UTC start time. Durations are in milliseconds. DNS-only
reports omit TCP. A requested TCP check skipped after DNS failure is marked
`[SKIP]` and has no connection time. A failed save returns 4 even when a
check failed. The terminal still shows the diagnostic result and the file error.

`formatReport` in `report.cpp` formats a single `DiagnosticResult` from
`runDiagnostics`. Both the console and `saveReport` use this text, so saving
does not repeat any network checks.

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

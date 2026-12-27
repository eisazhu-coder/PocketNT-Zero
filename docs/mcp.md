# MCP bridge

PocketNT Zero includes a small local [Model Context Protocol](https://modelcontextprotocol.io/)
(MCP) bridge. It is **disabled by default** and only starts when explicitly turned on.

## Status

- The bridge speaks a newline-delimited JSON-RPC 2.0 subset on a local abstract Unix socket.
- It is off unless the `POCKETNT_MCP` environment variable is `"1"`, or the app's *MCP bridge*
  toggle is on (the toggle writes that setting and passes the variable to the kernel).
- It is a first cut: window enumeration and clipboard control are not wired yet. Treat the tool
  surface below as experimental.

## Enable

From the app: open the side bar → **MCP bridge** → turn on **Enable the local MCP bridge**.
The change applies to the next Windows session; the app offers to restart Windows when it is
already running.

From a shell/debug build: set the environment variable before starting the kernel:

```
POCKETNT_MCP=1 ./pocketnt --root rootfs --session pocketnt.test pntshell.exe
```

## Transport

- Socket: abstract Unix stream `pocketnt-mcp.<pid>` (the pid of the session host).
- Peer check: only processes with the same UID may connect; other peers are closed immediately.
- Framing: one JSON-RPC 2.0 object per line, newline terminated.
- No network listener is created. Do not forward this socket to a untrusted host.

## Tools

| Tool | Arguments | What it does |
| --- | --- | --- |
| `session_info` | none | Returns the session's screen size, DPI, CPU count and host pid. |
| `start_program` | `command` (string) | Starts a program on the desktop. The command is a System32 name or a full Windows path; tabs separate arguments. Mirrors the display's `r\t...` start line. |
| `list_packages` | none | Lists discovered packaged (AppX/MSIX) apps: display name, family name and AUMID, one per line. |
| `activate_package` | `name` (string) | Activates a packaged app by family, full name, display name or AUMID. See [packaged-apps.md](packaged-apps.md). |
| `list_windows` | none | Present for discovery. Window enumeration is not exposed in this build. |

### Handshake

```json
{"jsonrpc":"2.0","id":1,"method":"initialize"}
```

```json
{"jsonrpc":"2.0","id":1,"result":{"protocolVersion":"2024-11-05","capabilities":{},"serverInfo":{"name":"pocketnt-zero-mcp","version":"0.1.9"}}}
```

List tools:

```json
{"jsonrpc":"2.0","id":2,"method":"tools/list"}
```

Start a program:

```json
{"jsonrpc":"2.0","id":3,"method":"tools/call","params":{"name":"start_program","arguments":{"command":"notepad.exe"}}}
```

## Security notes

- The bridge can start Windows programs on the user's behalf. It has no separate authentication
  beyond the same-UID check, so keep it off unless an MCP client on the same device needs it.
- It does not read or write the clipboard, and it cannot enumerate windows in this build.
- Future work: real window enumeration, clipboard read/write, and a stdio transport for MCP
  clients that spawn the bridge as a child process.

// Local MCP (Model Context Protocol) bridge.
//
// Disabled by default. It starts only when the POCKETNT_MCP environment variable is "1", and
// then serves a newline-delimited JSON-RPC 2.0 server on an abstract Unix stream socket that the
// same user can connect to. See docs/mcp.md.
#pragma once
#include <string>

namespace pn::win32k {

// Starts the bridge thread when enabled; returns at once otherwise. Called by the session host.
void mcp_start_if_enabled();

}  // namespace pn::win32k

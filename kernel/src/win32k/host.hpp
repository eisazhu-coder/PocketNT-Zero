// The session host: composes the screen, feeds input in, cleans up after dead processes.
#pragma once
#include <string>
#include <sys/types.h>
#include <vector>

#include "../nt.hpp"

namespace pn::win32k {

// The frame buffer (kFrameFd): a header page {u32 'PNTF', width, height, stride; u64 frames}
// and 32-bit BGRX rows, top down.
constexpr u64 kFrameHeader = 4096;
constexpr i32 kScreenMost = 3840;  // pixels each way; what is not used takes no memory
constexpr u64 kFrameSize = kFrameHeader + u64(kScreenMost) * kScreenMost * 4;

// Sets up the screen and the desktop's own picture (view.cpp), before anything runs.
void display_init(int w, int h);
[[noreturn]] void host_main(int liveness, int liveness_write, int w, int h, const std::string& socket,
                            const std::vector<std::string>& kernel_args);

// Has the display do something with a file or an address: "open PATH" or "share PATH".
bool tell_display(const std::string& text);
// Ends every program and the session; the display learns whether to start it again.
void end_session(bool restart);

// ---- Local MCP bridge (disabled unless POCKETNT_MCP=1) ----

// Starts a program on the desktop, the same as an "r\t..." line from the display.
pid_t mcp_start_program(const std::string& line);
// Best-effort JSON snapshot of the session's basic state (size, DPI, CPUs, pid).
std::string mcp_session_summary();
// Activate a packaged app by family/full/display/AUMID name; -1 if no package matches.
pid_t mcp_activate_package(const std::string& name);
// Newline-separated list of discovered packaged apps (display | family | AUMID).
std::string mcp_list_packages();

}  // namespace pn::win32k

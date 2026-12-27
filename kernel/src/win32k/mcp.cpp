// Local MCP bridge. See mcp.hpp.
//
// The protocol here is deliberately a small subset of JSON-RPC 2.0: one JSON object per line.
// The bridge is off unless POCKETNT_MCP=1, so it is not on the critical path of a normal session.
#include "mcp.hpp"

#include <ctype.h>
#include <fcntl.h>
#include <sys/socket.h>
#include <sys/un.h>
#include <unistd.h>

#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <thread>

#include "../log.hpp"
#include "host.hpp"

namespace pn::win32k {

namespace {

// ---- minimal JSON helpers (enough for the small requests this bridge receives) -------------

std::string escape(const std::string& in) {
    std::string out;
    out.reserve(in.size() + 2);
    for (char c : in) {
        switch (c) {
            case '"': out += "\\\""; break;
            case '\\': out += "\\\\"; break;
            case '\n': out += "\\n"; break;
            case '\r': out += "\\r"; break;
            case '\t': out += "\\t"; break;
            default:
                if (static_cast<unsigned char>(c) < 0x20) {
                    char buf[8];
                    std::snprintf(buf, sizeof buf, "\\u%04x", static_cast<unsigned char>(c));
                    out += buf;
                } else {
                    out += c;
                }
        }
    }
    return out;
}

size_t find_key(const std::string& s, const char* key) {
    std::string k = std::string("\"") + key + "\"";
    return s.find(k);
}

// The string value of `key` in `s`, with JSON escapes decoded. Empty when absent or not a string.
std::string json_string(const std::string& s, const char* key) {
    size_t p = find_key(s, key);
    if (p == std::string::npos) return "";
    p = s.find(':', p);
    if (p == std::string::npos) return "";
    p = s.find('"', p);
    if (p == std::string::npos) return "";
    ++p;
    std::string out;
    while (p < s.size()) {
        char c = s[p++];
        if (c == '\\' && p < s.size()) {
            char n = s[p++];
            out += (n == 'n') ? '\n' : n;
        } else if (c == '"') {
            break;
        } else {
            out += c;
        }
    }
    return out;
}

// The raw "id" token for the reply: a number, a quoted string, or null.
std::string json_id(const std::string& s) {
    size_t p = find_key(s, "id");
    if (p == std::string::npos) return "null";
    p = s.find(':', p);
    if (p == std::string::npos) return "null";
    while (p < s.size() && (s[p] == ' ' || s[p] == '\t')) ++p;
    if (p >= s.size()) return "null";
    if (s[p] == '"') {
        size_t e = s.find('"', p + 1);
        return e == std::string::npos ? "null" : s.substr(p, e + 1 - p);
    }
    size_t e = p;
    while (e < s.size() && (std::isdigit(static_cast<unsigned char>(s[e])) || s[e] == '-')) ++e;
    return s.substr(p, e - p);
}

// ---- replies -------------------------------------------------------------------------------

void send_line(int fd, const std::string& line) {
    std::string msg = line + "\n";
    size_t at = 0;
    while (at < msg.size()) {
        ssize_t n = ::send(fd, msg.data() + at, msg.size() - at, MSG_NOSIGNAL);
        if (n <= 0) return;
        at += static_cast<size_t>(n);
    }
}

std::string result(const std::string& id, const std::string& result_json) {
    return "{\"jsonrpc\":\"2.0\",\"id\":" + id + ",\"result\":" + result_json + "}";
}

std::string error(const std::string& id, int code, const char* message) {
    return "{\"jsonrpc\":\"2.0\",\"id\":" + id + ",\"error\":{\"code\":" + std::to_string(code) +
           ",\"message\":\"" + escape(message) + "\"}}";
}

std::string text_result(const std::string& text) {
    return "{\"content\":[{\"type\":\"text\",\"text\":\"" + escape(text) + "\"}]}";
}

const char* kToolsList =
    "{\"tools\":["
    "{\"name\":\"session_info\",\"description\":\"Basic session state: screen size, DPI, CPUs and pid.\"},"
    "{\"name\":\"start_program\",\"description\":\"Start a Windows program on the desktop. "
    "Takes arguments {\"command\": string} (program name in System32 or a full Windows path, "
    "tabs separate arguments).\"},"
    "{\"name\":\"list_packages\",\"description\":\"List discovered packaged (AppX/MSIX) apps: "
    "display name, family name and AUMID, one per line.\"},"
    "{\"name\":\"activate_package\",\"description\":\"Activate a packaged app by family, full name, "
    "display name or AUMID. Takes arguments {\"name\": string}.\"},"
    "{\"name\":\"list_windows\",\"description\":\"List top-level windows. Window enumeration is not "
    "exposed in this build; the tool is present so clients can discover it.\"}"
    "]}";

// Handles one request line. Returns the reply line, or empty to close the connection.
std::string handle(const std::string& req) {
    std::string id = json_id(req);
    std::string method = json_string(req, "method");
    PN_INFO("[mcp] request: %s", method.c_str());

    if (method == "initialize") {
        return result(id,
            "{\"protocolVersion\":\"2024-11-05\",\"capabilities\":{},"
            "\"serverInfo\":{\"name\":\"pocketnt-zero-mcp\",\"version\":\"0.1.9\"}}");
    }
    if (method == "tools/list") return result(id, kToolsList);
    if (method == "tools/call") {
        std::string tool = json_string(req, "name");
        if (tool == "session_info") return result(id, text_result(mcp_session_summary()));
        if (tool == "start_program") {
            std::string command = json_string(req, "command");
            if (command.empty()) return error(id, -32602, "missing argument \"command\"");
            pid_t pid = mcp_start_program("r\t" + command);
            return result(id, text_result("started pid " + std::to_string(pid)));
        }
        if (tool == "list_packages") {
            std::string list = mcp_list_packages();
            return result(id, text_result(list.empty() ? "no packaged apps found" : list));
        }
        if (tool == "activate_package") {
            std::string name = json_string(req, "name");
            if (name.empty()) return error(id, -32602, "missing argument \"name\"");
            pid_t pid = mcp_activate_package(name);
            if (pid < 0) return error(id, -32602, "no packaged app matches that name");
            return result(id, text_result("activated packaged app, pid " + std::to_string(pid)));
        }
        if (tool == "list_windows") {
            return result(id, text_result("window enumeration is not exposed in this build"));
        }
        return error(id, -32601, "unknown tool");
    }
    if (method == "shutdown" || method == "exit") return "";
    return error(id, -32601, "unknown method");
}

void serve_client(int fd) {
    char buf[8192];
    std::string line;
    while (true) {
        ssize_t n = ::read(fd, buf, sizeof buf);
        if (n <= 0) break;
        for (ssize_t i = 0; i < n; ++i) {
            if (buf[i] != '\n') {
                line.push_back(buf[i]);
                continue;
            }
            if (!line.empty()) {
                std::string reply = handle(line);
                if (!reply.empty()) send_line(fd, reply);
                line.clear();
            }
        }
    }
    ::close(fd);
}

void listen_loop() {
    int s = ::socket(AF_UNIX, SOCK_STREAM | SOCK_CLOEXEC, 0);
    if (s < 0) {
        logf("[mcp] socket: %s", strerror(errno));
        return;
    }
    struct sockaddr_un a{};
    a.sun_family = AF_UNIX;
    char name[64];
    std::snprintf(name, sizeof name, "pocketnt-mcp.%d", getpid());
    std::strncpy(a.sun_path + 1, name, sizeof a.sun_path - 2);
    socklen_t len = static_cast<socklen_t>(offsetof(struct sockaddr_un, sun_path) + 1 + std::strlen(name));
    if (::bind(s, reinterpret_cast<struct sockaddr*>(&a), len) != 0 || ::listen(s, 2) != 0) {
        logf("[mcp] bind %s: %s", name, strerror(errno));
        ::close(s);
        return;
    }
    PN_INFO("[mcp] listening on abstract socket %s", name);
    for (;;) {
        int fd = ::accept4(s, nullptr, nullptr, SOCK_CLOEXEC);
        if (fd < 0) {
            ::usleep(100000);
            continue;
        }
        // Same-user only, like the display socket.
        struct ucred who{};
        socklen_t n = sizeof who;
        if (::getsockopt(fd, SOL_SOCKET, SO_PEERCRED, &who, &n) != 0 || who.uid != getuid()) {
            ::close(fd);
            continue;
        }
        std::thread(serve_client, fd).detach();
    }
}

}  // namespace

void mcp_start_if_enabled() {
    const char* e = std::getenv("POCKETNT_MCP");
    bool on = e != nullptr && std::strcmp(e, "1") == 0;
    if (!on) return;
    std::thread(listen_loop).detach();
}

}  // namespace pn::win32k

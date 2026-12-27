// Packaged-app discovery and activation. See packages.hpp.
#include "packages.hpp"

#include <algorithm>
#include <cctype>
#include <cstring>
#include <dirent.h>
#include <fstream>
#include <mutex>
#include <sstream>
#include <sys/stat.h>
#include <unordered_map>

#include "fs.hpp"
#include "log.hpp"

namespace pn::packages {
namespace {

std::mutex g_mu;
std::vector<PackageInfo> g_pkgs;
const PackageInfo* g_active = nullptr;
std::unordered_map<std::u16string, std::u16string> g_state;

// ---- minimal AppxManifest.xml parsing ------------------------------------------------------

std::string read_file(const std::string& host) {
    std::ifstream f(host, std::ios::binary);
    if (!f) return {};
    std::ostringstream ss;
    ss << f.rdbuf();
    return ss.str();
}

// Value of attribute `attr_name` on the first tag `tag` in the UTF-8 manifest.
std::string attr(const std::string& xml, const char* tag, const char* attr_name) {
    size_t t = xml.find(tag);
    if (t == std::string::npos) return {};
    size_t a = xml.find(attr_name, t);
    if (a == std::string::npos) return {};
    a = xml.find('=', a);
    if (a == std::string::npos) return {};
    a = xml.find('"', a);
    if (a == std::string::npos) return {};
    size_t e = xml.find('"', a + 1);
    if (e == std::string::npos) return {};
    return xml.substr(a + 1, e - a - 1);
}

// Element text between <tag> and </tag>, UTF-8.
std::string element(const std::string& xml, const char* tag) {
    std::string open = std::string("<") + tag;
    size_t o = xml.find(open);
    if (o == std::string::npos) return {};
    o = xml.find('>', o);
    if (o == std::string::npos) return {};
    ++o;
    std::string close = std::string("</") + tag + ">";
    size_t c = xml.find(close, o);
    if (c == std::string::npos) return {};
    return xml.substr(o, c - o);
}

bool same_i(const std::u16string& a, const std::u16string& b) {
    if (a.size() != b.size()) return false;
    for (size_t i = 0; i < a.size(); ++i)
        if (std::tolower(static_cast<unsigned char>(a[i])) != std::tolower(static_cast<unsigned char>(b[i])))
            return false;
    return true;
}

std::string join_path(const std::string& dir, const std::string& name) {
    if (dir.empty()) return name;
    if (dir.back() == '/' || dir.back() == '\\') return dir + name;
    return dir + "/" + name;
}

bool is_dir(const std::string& host) {
    struct stat st;
    return ::stat(host.c_str(), &st) == 0 && S_ISDIR(st.st_mode);
}

PackageInfo parse(const std::string& root_host, const std::string& folder) {
    PackageInfo info;
    std::string xml = read_file(join_path(root_host, "AppxManifest.xml"));
    if (xml.empty()) return info;

    std::string name = attr(xml, "Identity", "Name");
    std::string publisher = attr(xml, "Identity", "Publisher");
    info.version = widen(attr(xml, "Identity", "Version"));
    info.full_name = widen(folder);
    info.family_name = (!name.empty() && !publisher.empty()) ? widen(name + "_" + publisher) : widen(folder);

    std::string display = element(xml, "DisplayName");
    info.display_name = display.empty() ? info.family_name : widen(display);

    std::string app_id = attr(xml, "Application", "Id");
    std::string exe = attr(xml, "Application", "Executable");
    info.app_id = widen(app_id);
    if (!exe.empty()) info.entry_exe = host_to_dos(join_path(root_host, exe));
    info.aumid = info.family_name + u"!" + info.app_id;
    info.root_host = root_host;
    return info;
}

}  // namespace

void init() {
    std::lock_guard lk(g_mu);
    g_pkgs.clear();
    g_active = nullptr;

    ResolvedPath rp;
    if (!nt_success(resolve_nt_path(u"\\??\\C:\\Program Files\\WindowsApps", rp))) {
        PN_INFO("[packages] WindowsApps not found");
        return;
    }
    DIR* d = ::opendir(rp.host.c_str());
    if (!d) {
        PN_INFO("[packages] cannot open %s", rp.host.c_str());
        return;
    }
    while (dirent* e = ::readdir(d)) {
        std::string folder = e->d_name;
        if (folder == "." || folder == "..") continue;
        std::string root = join_path(rp.host, folder);
        if (!is_dir(root)) continue;
        PackageInfo info = parse(root, folder);
        if (!info.entry_exe.empty()) g_pkgs.push_back(std::move(info));
    }
    ::closedir(d);
    std::sort(g_pkgs.begin(), g_pkgs.end(), [](const PackageInfo& a, const PackageInfo& b) {
        return a.display_name < b.display_name;
    });
    PN_INFO("[packages] discovered %u packaged app(s)", static_cast<unsigned>(g_pkgs.size()));
}

const std::vector<PackageInfo>& list() {
    std::lock_guard lk(g_mu);
    return g_pkgs;
}

const PackageInfo* find(const std::u16string& name) {
    std::lock_guard lk(g_mu);
    for (const auto& p : g_pkgs) {
        if (same_i(p.family_name, name) || same_i(p.full_name, name) || same_i(p.display_name, name) ||
            same_i(p.aumid, name) || same_i(p.app_id, name))
            return &p;
    }
    return nullptr;
}

bool activate(const std::u16string& name, std::u16string& entry_exe) {
    std::lock_guard lk(g_mu);
    for (const auto& p : g_pkgs) {
        if (same_i(p.family_name, name) || same_i(p.full_name, name) || same_i(p.display_name, name) ||
            same_i(p.aumid, name) || same_i(p.app_id, name)) {
            entry_exe = p.entry_exe;
            g_active = &p;
            return true;
        }
    }
    return false;
}

const PackageInfo* active() {
    std::lock_guard lk(g_mu);
    return g_active;
}

bool state_repo_get(const std::u16string& path, std::u16string& out) {
    std::lock_guard lk(g_mu);
    auto it = g_state.find(path);
    if (it == g_state.end()) return false;
    out = it->second;
    return true;
}

void state_repo_set(const std::u16string& path, const std::u16string& value) {
    std::lock_guard lk(g_mu);
    g_state[path] = value;
}

}  // namespace pn::packages

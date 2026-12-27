// Packaged-app (AppX / MSIX) discovery and activation.
//
// This is the package-identity layer that packaged Windows apps expect: it discovers the packages
// under "C:\Program Files\WindowsApps", parses their AppxManifest.xml, and resolves an app name
// (package family name, full name, display name or AUMID) to its entry executable so the existing
// program launcher can start it.
//
// What is intentionally not here yet: the StateRepository WinRT API, package identity injected
// into the PEB, and the XAML / Windows.UI.Composition runtime these apps draw with. Those are
// separate layers; see docs/packaged-apps.md.
#pragma once
#include <string>
#include <vector>

#include "nt.hpp"

namespace pn::packages {

struct PackageInfo {
    std::u16string family_name;  // <Name>_<Publisher>
    std::u16string full_name;    // folder name: family_Publisher_Architecture_Resource_Version
    std::u16string display_name;
    std::u16string version;
    std::u16string app_id;        // Application Id
    std::u16string aumid;        // family!app_id
    std::u16string entry_exe;    // DOS path of the entry executable
    std::string root_host;        // host directory the package lives in
};

// Scans WindowsApps and parses manifests once. Safe to call again; the cache is rebuilt.
void init();

// All discovered packages, sorted by display name then family name.
const std::vector<PackageInfo>& list();

// Resolves by family name, full name, display name or AUMID, case-insensitively. nullptr if none.
const PackageInfo* find(const std::u16string& name);

// Activation: resolve a packaged app and fill its entry executable DOS path. Records the active
// package identity so the next spawn inherits the PACKAGE_* environment. Returns false if no
// package matches.
bool activate(const std::u16string& name, std::u16string& entry_exe);

// The package the last activate() resolved, if any. Used to attach identity to the launched process.
const PackageInfo* active();

// Minimal StateRepository placeholder: an in-memory key/value store for packaged-app settings.
// The real StateRepository is a COM/WinRT API; this keeps a home for those reads until that lands.
bool state_repo_get(const std::u16string& path, std::u16string& out);
void state_repo_set(const std::u16string& path, const std::u16string& value);

}  // namespace pn::packages

# Packaged apps (AppX / MSIX), the Store and Settings

The Windows Store, Settings, the Windows Start menu and the built-in taskbar are *packaged apps*
(AppX/MSIX), not classic `.exe` programs with shortcuts. Running them needs several layers that a
classic-program launcher does not have. This page records which layers exist in PocketNT Zero and
which are still missing.

## Layers and current status

| Layer | Role | Status in PocketNT Zero |
| --- | --- | --- |
| Package discovery | Find packages under `C:\Program Files\WindowsApps`, read `AppxManifest.xml` | Implemented: `kernel/src/packages.cpp` |
| Package identity | Family name, full name, version, app id, AUMID, entry executable | Implemented in the package record; `PACKAGE_*` environment is set when a package is activated. Full PEB identity (package SID, package path) is still pending. |
| Activation | Resolve a family/full/display/AUMID name to the entry executable and start it | Implemented: `packages::activate` and the host wrapper `mcp_activate_package`; exposed over MCP as `activate_package`. |
| State repository | Persistent packaged-app settings read/written through a WinRT COM API | Placeholder: an in-memory key/value store (`packages::state_repo_get/set`). The real StateRepository COM/WinRT API is not implemented. |
| XAML / Windows.UI.Composition | The UI toolkit these apps draw with; talks to a compositor over an undocumented protocol | Missing. This is the hard blocker for anything Settings/Store-shaped to actually render. |
| Shell listing | Show packaged apps in the Start menu and switcher | Missing: the shell still enumerates classic `.lnk` shortcuts only. |

## What works today

- The session host scans `WindowsApps` at startup and parses each manifest's `Identity`,
  `DisplayName`, `Application Id` and `Executable`.
- A package can be resolved by family name, full name, display name or AUMID (case-insensitive).
- On activation the entry executable is handed to the existing program launcher, and the active
  package is recorded so the launched process inherits `PACKAGE_FAMILY_NAME`, `PACKAGE_FULL_NAME`
  and `PACKAGE_APP_ID`.
- The MCP bridge (off by default, see [mcp.md](mcp.md)) exposes:
  - `list_packages`: discovered packaged apps, one per line.
  - `activate_package`: start a packaged app by name.

## Why the Store and Settings still do not open

Even once a packaged app's entry executable is located, these apps draw their UI with XAML and
compose through `Windows.UI.Composition`. PocketNT Zero has no XAML parser, no composition compositor
and no WinRT activation stack. The entry executable itself may start, but it cannot create its
windows without that runtime. This is the separate, large body of work described on the
[roadmap](roadmap.md); the package identity and activation layer here is the groundwork for it.

## System services

The kernel starts the normal service processes: `services.exe`, `lsass.exe`, `svchost.exe`, the
EventLog service and the theme loader. Some services that classic programs depend on do not run yet:
the Task Scheduler, the Windows Firewall, Print Management, WMI and the network icon's service. Those
are service-configuration / component gaps, separate from the packaged-app layers above.

## Follow-ups, in order

1. Attach the full package identity to the PEB (package SID, package root, package path) instead of
   only the environment variables.
2. Persist the StateRepository placeholder to a real registry-backed store, and expose it behind a
   WinRT/COM-shaped API as the XAML stack lands.
3. Read the package list from the shell and add packaged apps to the Start menu and switcher.
4. Build the XAML / composition runtime on top of the existing compositor before Settings or the
   Store can render.

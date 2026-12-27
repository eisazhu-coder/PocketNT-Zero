# Roadmap

The aim: run real Windows software on Android, more of it with each version, and run it well.

Two decisions stand:

- **ARM64 only.** PocketNT runs native ARM64 programs. x86 and x64 programs are not a goal, neither by a
  translator of its own nor by hosting the one in Windows.
- **English first.** PocketNT, its documentation and its tests are to work with an English Windows before any other.
  Chinese stays supported, and other languages follow.

## 0.1.0 (done)

The first public version. A phone is all it takes to get to a Windows desktop and run programs.

| Area | What there is |
| --- | --- |
| Kernel | Loader, memory, files, registry, processes, local RPC, COM, services, sockets, a user account that logs on |
| Desktop | Icons, folder windows, the Recycle Bin; PocketNT's own Start menu, taskbar and window switcher |
| Graphics | Direct3D 11 on the phone's GPU, Direct2D, DirectWrite; Direct3D 9 and 12 on the processor |
| Frameworks | .NET Framework, PowerShell, MSI installers, sound, Microsoft Edge |
| Phone | Setup that downloads Windows, touch and keyboard, programs as Android windows, the phone's files as a drive |
| Languages | English and Simplified Chinese, for Windows and for the app. All tests pass with both |

## 0.1.1 (done)

A report from somebody else's phone says enough to fix the problem, and can be made with nothing but the phone.

- The app shows a report to copy or share: phone, GPU and driver, Android version, how Windows started, the log, without the
  names of the user's files.
- When Windows or the desktop does not start, the app says why.
- Where a GPU or its driver does not fit, the processor draws instead, without a setting to find.
- The app tells of new versions.
- A weekly check that Microsoft still offers the Windows images the app downloads.

## 0.1.2 (done)

Everybody can install the app, or is told why Windows cannot run; and the tests see what users see.

- On Android before 12 the app says what it needs, instead of Android's "problem parsing the package".
- Tests of the app itself on the device, and of Edge, which has to stay open.
- A second Android to test on: an emulator with Android 15, where the processor draws.

## 0.1.3 (done)

The current Windows, more programs, sharp text, and less waiting.

- The app installs the Windows that Microsoft offers now, 26H2, in English or Simplified Chinese, and only that is tested.
  A 24H2 that is installed goes on working.
- [A list of programs](programs.md) with 19 native ARM64 ones to begin with, each with a smoke test on the device. Among them
  are an Electron program, current .NET, and a browser that is not Windows' own.
- Programs draw at the DPI of the screen, instead of a scaled picture of 96 DPI, wherever the GPU can be used.
- The keyboard comes by itself in programs that draw their own caret, such as Edge.
- PowerShell starts within 2 seconds on the Pixel, instead of 9: the shell has Windows compile .NET's libraries once.
- Less power when nothing happens, and Edge does not stay in memory after its last window closed.
- Android 12 works, also with the older Linux many phones have there. The build looks for calls Android 12 lacks, and an
  emulator with Android 12 is the third Android to test on.

## 0.1.4 (done)

The GPU of more phones.

- Direct3D 11 draws on Adreno, Samsung's Xclipse and Mali, and where the driver has only Vulkan 1.1. Users wrote and tried much of it.
- One phone stands in for the others in a test of its own; what their drivers do shows only on them.
- Where a GPU draws something wrong, the user can do without it.

## 0.1.5 (done)

- Processors of ARMv8.0: the kernel does the work of the atomic instructions they lack.
- Full storage no longer damages the registry.
- What users wrote: Chrome and video, Direct3D 11.1, text in Qt programs, gestures with three and four fingers, better reports.

## 0.1.6 (done)

- The log is a file that users attach to an issue. It has the last three starts of Windows.
- GitHub runs the guest tests for every pull request.

## 0.1.7 (done)

- Windows keeps the user's own folder when a program loads the profile, and gets it back where it had lost it.
- Transparent windows are put together faster.

## 0.1.8 (done)

- Android ends Windows less often: services share processes, so that there are fewer than Android's limit.
- Windows' message for programs that are not for ARM64 has its text.
- Sockets, jobs, processes and window classes answer more of what programs ask.

## 0.1.9 (done)

- Files, pictures and web pages open; a picture viewer; the screen stays on while a video plays.
- Windows' scale can be set, and pixels are sharp.
- Edge and RPCSS no longer end when many threads start, or programs end, at the same time.
- Programs for Intel and AMD get a clear message.

What comes next is decided by what users report. Fixes go into small versions of their own.

## All along: more phones

PocketNT is developed on one phone, a Pixel 10 Pro with a PowerVR GPU; there is none with Adreno or Mali to test on. So this
has no version of its own, and goes as far as reports from users carry it.

- Reports from other phones come first among the fixes. The app makes them: *Help and feedback* → *Report a problem*.
- Where a GPU fails its check, the processor draws, so that the desktop and ordinary programs can be used.
- The emulator stands in for other Androids, but not for their GPUs.
- Also not tried for real yet: drive D: inside the app, a microphone, an external display with mouse and keyboard, and
  Android's split screen.

## 0.2.0: Known to work on other phones

This number waits until users have confirmed that the desktop and Direct3D 11 on the GPU work on at least one phone with
Adreno and one with Mali.

## 1.0: Everyday use

Goal: enough programs, well enough tested, to rely on.

- The compatibility list has 30 programs or more.
- Benchmarks of these programs, kept from version to version: start time, memory, frame rate.
- Stronger walls between programs: security descriptors, restricted tokens and integrity levels are enforced.
- **Done when** all tests of the list pass three times in a row.

## Later

- **Portrait-native shell.** The display already resizes to a portrait screen and programs scale
  proportionally, but the bundled Start menu and taskbar are still arranged for a wide screen.
  Making them layout-aware for a tall screen is a shell-side task.
- **Packaged apps (partial).** The kernel now discovers AppX/MSIX packages under
  `C:\Program Files\WindowsApps`, records package identity, resolves activation, and keeps a
  StateRepository placeholder (`kernel/src/packages.cpp`); a packaged app's entry executable can be
  started through the host or the MCP bridge. Still missing before the Store/Settings actually render:
  the XAML / Windows.UI.Composition runtime, the real WinRT StateRepository COM API, PEB package
  identity, and Start-menu listing of packages. See [packaged-apps.md](packaged-apps.md).
- **MCP.** The local bridge is in and off by default; next are real window enumeration, clipboard
  read/write, and a stdio transport for clients that spawn it as a child process.

- **More languages** for Windows and the app, each after a pass of all tests: Traditional Chinese, Japanese and Korean first.
- **Packaged apps**: the package platform and XAML, with `Windows.UI.Composition` drawn on the GPU.
  Settings and the Store's apps need them.
  They would also bring Windows' own Start menu and taskbar, which are XAML programs in such packages; until then
  PocketNT has its own. XAML talks to the compositor in an undocumented protocol, and the packages need
  identity, a state repository and activation, so this is a project of its own.

## Known limits

Apart from what the next versions are about:

- Task Scheduler, Firewall and Print Management do not work, since their services do not run; Start
  leaves them out. Device Manager ends when it shows its tree. Local Users and Groups and `net user`
  need services that are not started.
- .NET programs start slowly in the first minutes after Windows was installed, until the libraries of .NET are compiled.
- Remote Desktop Connection stops where it asks for the password, in a window made with XAML.
- The network icon's service says that there is no connection, though there is. Programs that ask it may believe that.
- AAC sound does not play: Windows' decoder asks for a license check that PocketNT does not have.
- Where a program draws its caret itself, PocketNT looks for it in the picture after a tap. A caret that does not blink, or
  fades, is not found; then the keyboard has to be opened from the bar.
- Edge's pages do not run in app containers, which need the firewall's service, and its first-run pages
  are turned off. Restricted tokens and integrity levels are kept but not enforced, so its sandbox
  protects less than on Windows.
- Textures cannot be shared between processes that draw with Direct3D 11 on the GPU.
- Low-level keyboard and mouse hooks are accepted but not called, and hooks for all threads see only
  those of the program that set them.
- Security descriptors are kept with files but not enforced.
- There is one DPI for the whole session, set when Windows starts. Programs that do not know about DPI are not scaled; they
  are told that they are aware of it.
- `TranslateMessage` knows a US keyboard only; text from Android's keyboard is not affected.
- Performance Monitor lacks some counters, `tasklist` needs WMI, which does not run, and the on-screen
  keyboard, Magnifier and Narrator do not start.

## Measurements

On a Pixel 10 Pro. The desktop at rest takes 255 MB of memory and 13 processes, and its icons are on the screen 7.5 seconds after
the start.

Direct3D 11, by `gpu.exe -b` (1280×720, no window, time until the frame is finished):

| Load | WARP | GPU |
| --- | --- | --- |
| one textured triangle | 16–19 ms | 1.4–2.2 ms |
| 100 cubes, new constants for each | 172–182 ms | 3.8–4.4 ms |
| 2000 cubes, one set of constants | 186–205 ms | 12–17 ms |
| the whole target, 50 steps a pixel | 141–145 ms | 17–19 ms |

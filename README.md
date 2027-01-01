# Hemocore Universal

A native Blood desktop app for monitoring laptop cooling, editing fan curves and previewing keyboard lighting. This project is independent of [Hemocore for OMEN](https://github.com/krvnn0/hemocore-blood). It has its own binary, desktop entry and presets.

![Cooling dashboard](previews/cooling.png)

[Lighting preview](previews/lighting.png) · [Profile library](previews/profiles.png)

## Hardware support

Linux reads the model, motherboard, available platform profiles, supported CPU and GPU temperature sensors, and up to two fan tachometers through sysfs. Fan gauges use a 6200 RPM reference scale. Temperatures and speeds come from the device. A dash means the reading is unavailable.

**Monitoring mode** keeps edits local. **Connected mode** sends changes immediately to an existing compatible Hemocore daemon on /run/hemocore.sock. Physical fan and four-zone RGB control currently rely on that OMEN backend. This installer never installs a privileged service or a kernel driver. A detected fan sensor alone does not imply fan speed control.

Windows and macOS are experimental preset editors with hardware communication disabled. Only Linux builds have been tested.

## Linux setup

Use Wayland, a Vulkan driver and [Blood 0.0.30](https://github.com/anomalyco/blood/releases/tag/v0.0.30). Install Blood in ~/.blood/bin or add it to PATH. On Arch Linux install the following dependencies.

```bash
sudo pacman -S --needed git base-devel clang wayland vulkan-icd-loader libxcb libxkbcommon freetype2 harfbuzz fontconfig unzip
```

Extract the appropriate Linux ZIP from [wgpu-native v29](https://github.com/gfx-rs/wgpu-native/releases/tag/v29.0.1.1) into ~/.local/wgpu-native. Check for include/webgpu/webgpu.h, include/webgpu/wgpu.h and lib/libwgpu_native.so under that folder. Keep the library in place after installation.

From the extracted project folder, run as your regular user.

```bash
./install.sh
~/.local/bin/hemocore-universal
```

Use ./build.sh for compilation and tests alone. The first build needs network access for locked packages. The app is also available as **Hemocore Universal** in your desktop menu.

## Using the studio

- **Cooling** shows temperature and RPM gauges. Drag fan curve points, fine tune their values and review the history graph.
- **Lighting** previews four zones. Pick a zone, use the color field or enter a hex value, then choose an effect.
- **Profiles** loads factory settings and stores your own presets. Linux separates them by motherboard under ~/.config/hemocore-universal or XDG_CONFIG_HOME.
- **Pause motion** freezes decorative movement while telemetry continues to update. Set HEMOCORE_MOTION=off to start paused. Set HEMOCORE_PAGE to cooling, lighting or profiles to select the start page.

## Experimental desktop builds

Install the [Blood toolchain and native compiler for your OS](https://github.com/anomalyco/blood#get-started). On macOS use Apple Silicon with Xcode Command Line Tools. On Windows use the x64 Blood bootstrap environment with the Windows SDK. Run blood check and blood test, then build with the command for your platform.

```sh
# macOS
blood build hemocore_universal.main -o hemocore-universal
./hemocore-universal
```

```powershell
# Windows
blood build hemocore_universal.main -o hemocore-universal.exe
.\hemocore-universal.exe
```

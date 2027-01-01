# Hemocore Universal

A native Blood desktop app for monitoring laptop cooling, editing fan curves and previewing keyboard lighting. This project is independent of [Hemocore for OMEN](https://github.com/krvnn0/hemocore-blood). It has its own binary, desktop entry and presets.

## Compatibility at a glance

**Universal does not mean every laptop can be controlled.** Only the Linux build has been tested. A laptop can report temperatures and fan speeds without allowing software to change its fans or lighting.

| Feature | Linux | Windows | macOS |
| --- | --- | --- | --- |
| Desktop interface and preset editing | Build and rendering tested | Experimental, unverified | Experimental, unverified |
| Device detection and sensor readings | Partial, depends on kernel drivers | Unavailable | Unavailable |
| Physical fan control | Compatible HP OMEN hardware with the separate daemon | Unavailable | Unavailable |
| Physical keyboard lighting | Compatible four-zone OMEN keyboards with the daemon and RGB driver | Unavailable | Unavailable |

Check the mode beneath the animated pulse before applying a preset. **Monitoring** and **Preset editor** keep edits local. **Connected** sends changes to the hardware service. If lighting is preview-only, the keyboard graphic changes locally.

![Cooling dashboard](previews/cooling.png)

[Lighting preview](previews/lighting.png) · [Profile library](previews/profiles.png)

## Hardware support

Linux reads the model, motherboard, available platform profiles, supported CPU and GPU temperature sensors, and up to two fan tachometers through sysfs. Fan gauges use a 6200 RPM reference scale. Temperatures and speeds come from the device. A dash means the reading is unavailable.

The Linux app looks for the [OMEN hardware service](https://github.com/krvnn0/hemocore-blood) at `/run/hemocore.sock`. This installer does not install a privileged service or kernel driver. Other manufacturers require their own control backends, and firmware may restrict access even with a driver.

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

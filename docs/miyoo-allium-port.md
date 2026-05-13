---
post_title: Miyoo Allium Port Notes
author1: Retris maintainers
post_slug: miyoo-allium-port
microsoft_alias: n/a
featured_image: n/a
categories: [Documentation]
tags: [miyoo, allium, build]
ai_note: AI-assisted from implementation notes and Allium repository inspection.
summary: Build, runtime, logging, input, and graphics notes for the Miyoo Allium port.
post_date: 2026-05-13
---

## Build

Use the Allium build helper from the repository root:

```bash
./build-miyoo-allium.sh
```

The script expects the local Miyoo toolchain at `../toolchain`. It configures
CMake with `RETRIS_MIYOO_ALLIUM=ON`, builds the `miyoo-allium` target, and
copies the final package to:

```text
dist/miyoo-allium/Retris.pak
```

## Runtime Logging

Logging is disabled by default. This prevents regular launches from creating or
truncating `retris.log` on the SD card.

Enable logging explicitly with one of these flags:

```bash
./retris --log
./retris --debug-log
./retris --enable-logging
```

When enabled, logs are written to `retris.log` in the working directory.

## Rendering

The Allium build uses `RendererSoftware.cpp` and SDL's software renderer. SDL2's
portable video backends are not useful on the Miyoo Mini because the locally
built SDL2 only exposes offscreen/dummy-style output on device.

The renderer therefore copies SDL's software-rendered frame to `/dev/fb0`.
The framebuffer path handles:

- The device framebuffer size reported as `752x560`.
- BGRA pixel ordering.
- 180-degree framebuffer rotation.
- Aspect-preserving scaling from SDL's reported native mode.

## Input

Miyoo input is read directly from `/dev/input/event*` and converted into Retris
actions. The verified physical mapping is documented in
[miyoo-allium-input-mapping.md](miyoo-allium-input-mapping.md).

Launch with `--log` to capture raw input lines for debugging:

```text
Raw input /dev/input/event0 code=57 value=1 button=A mapped=Return
```

## Allium Toolkit Findings

The Allium repository uses a different build setup from the local `../toolchain`:

- Allium builds Rust binaries with `cargo zigbuild` targeting
  `armv7-unknown-linux-gnueabihf.2.28`.
- Allium's Makefile uses the Docker image
  `mholdg16/miyoomini-toolchain:latest` for some packaging and RetroArch work.
- The local `../toolchain` is based on Shauninman's Miyoo Mini GCC 8.3 toolchain
  plus a Debian cross-binutils compatibility layer.

Allium's own launcher UI does not appear to use SDL or OpenGL. It renders with
Rust `tiny-skia` into `/dev/fb0`, using the same broad framebuffer facts as this
port: BGRA pixels and 180-degree rotation.

Acceleration does exist in Allium-adjacent runtime pieces, but not as a simple
switch in the local CMake toolchain:

- Allium's bundled RetroArch notes say its Miyoo video driver mainly uses the
  hardware 2D engine `MI_GFX`.
- Allium includes proprietary Miyoo libraries such as `libmi_gfx.so` and
  `libmi_disp.so` in `third-party/my283`.
- The bundled PICO-8 app carries a custom SDL2 stack with `libSDL2-2.0.so.0`,
  `libEGL.so`, `libGLESv2.so`, and `libneonarmmiyoo.so`.
- The PICO-8 launcher sets `SDL_VIDEODRIVER=mmiyoo`, `SDL_AUDIODRIVER=mmiyoo`,
  and `EGL_VIDEODRIVER=mmiyoo`.

Using the accelerated `mmiyoo` SDL2 path would require switching away from the
statically built SDL2 used by this project, packaging the custom dynamic SDL2 and
EGL/GLES libraries, setting the matching runtime environment, and validating the
ABI on hardware.
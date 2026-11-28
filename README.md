# Retris

A falling-block puzzle game for Windows. Extract the release and run `retris.exe`. Keep `retris.ttf` and `shader.glsl` beside the executable for the pixel font and CRT effect.

Use the arrow keys to move, rotate clockwise and soft drop. Press **Space** to hard-drop one piece, **C** to hold and **P** to pause or resume. **F11** switches fullscreen. The title menu includes the starting level, garbage rows, palette, CRT effect and directional repeat timing.

Build with Visual Studio's C++ x64 toolchain and CMake by running `build.bat`. The executable is in `dist/` and the release ZIP is in `dist/releases/`.

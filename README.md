# 3D Rotating Cube in Windows Terminal

A minimal 3D wireframe cube rendered directly in the Windows console, written in C++ with no external dependencies - just the WinAPI.

## How to build

Open the solution in Visual Studio and press **Ctrl+F5**.

## How it works

### Console setup

The console is configured via `InitConsole()`:
- Font size is set to **2x2 pixels** per character cell using `SetCurrentConsoleFontEx`
- Buffer and window are sized to **256x240** characters, giving a **512x480 px** window
- The cursor is hidden to avoid flickering

The order of WinAPI calls matters: shrink the window first, then resize the buffer, then set the font, then expand the window - otherwise Windows returns an error.

### Rendering pipeline

Each frame goes through these steps:

1. **Rotate** - the 8 cube vertices are rotated around the Y axis and then the X axis using standard rotation matrices
2. **Project** - each 3D point is projected to 2D screen coordinates using perspective division: `screen_x = W/2 + x * scale / (z + camera_z)`
3. **Draw edges** - the 12 cube edges are rasterized into a boolean pixel buffer using Bresenham's line algorithm
4. **Output** - the pixel buffer is converted to a `CHAR_INFO` array: lit pixels use the Unicode full-block character (U+2588) with white color, empty pixels are spaces with black color. The entire frame is sent to the console in one `WriteConsoleOutputW` call to avoid tearing

### Why U+2588 and not ASCII

ASCII characters like `#` or `*` have gaps and get ClearType subpixel rendering artifacts. The full-block character fills the entire character cell, so at small font sizes it behaves like a clean pixel with no fringing.

## Adjusting the resolution

The default resolution is **256x240 at 2x2 font**, which gives a 512x480 window. If this does not fit your screen or looks wrong, change these values at the top of `3d-cube.cpp`:

```cpp
const int SCREEN_W = 256;  // characters wide
const int SCREEN_H = 240;  // characters tall
```

And in `InitConsole()`:

```cpp
fontInfo.dwFontSize = { 2, 2 };  // pixel size of each character cell
```

Common combinations:

| Resolution | Font size | Window size |
|------------|-----------|-------------|
| 256 x 240  | 2 x 2     | 512 x 480   |
| 160 x 90   | 8 x 8     | 1280 x 720  |
| 320 x 240  | 4 x 4     | 1280 x 960  |

If the window is too large for your display, use a smaller font or lower the resolution.

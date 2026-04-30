#include <windows.h>
#include <cmath>
#include <cstring>

// Each character = 2x2 px pixel, so 256x240 chars = 512x480 window
const int SCREEN_W = 256;
const int SCREEN_H = 240;
const float CAMERA_Z = 5.0f;

struct Vec3 { float x, y, z; };

Vec3 Rotate(Vec3 v, float angleX, float angleY)
{
    float cosY = cosf(angleY), sinY = sinf(angleY);
    float rx = v.x * cosY + v.z * sinY;
    float rz = v.z * cosY - v.x * sinY;

    float cosX = cosf(angleX), sinX = sinf(angleX);
    float ry = v.y * cosX - rz * sinX;
    rz       = v.y * sinX + rz * cosX;

    return { rx, ry, rz };
}

void Project(Vec3 p, int& screenX, int& screenY)
{
    float depth = p.z + CAMERA_Z;
    screenX = (int)(SCREEN_W / 2 + p.x * 100.0f / depth);
    screenY = (int)(SCREEN_H / 2 - p.y * 100.0f / depth);
}

void DrawLine(bool pixels[][SCREEN_W], int x0, int y0, int x1, int y1)
{
    int dx = abs(x1 - x0), dy = abs(y1 - y0);
    int sx = x0 < x1 ? 1 : -1;
    int sy = y0 < y1 ? 1 : -1;
    int err = dx - dy;

    while (true)
    {
        if (x0 >= 0 && x0 < SCREEN_W && y0 >= 0 && y0 < SCREEN_H)
            pixels[y0][x0] = true;

        if (x0 == x1 && y0 == y1) break;

        int e2 = 2 * err;
        if (e2 > -dy) { err -= dy; x0 += sx; }
        if (e2 <  dx) { err += dx; y0 += sy; }
    }
}

void InitConsole(HANDLE console)
{
    // Shrink window to minimum first so we can resize the buffer freely
    SMALL_RECT minRect = { 0, 0, 1, 1 };
    SetConsoleWindowInfo(console, TRUE, &minRect);

    // Set buffer size
    COORD bufferSize = { SCREEN_W, SCREEN_H };
    SetConsoleScreenBufferSize(console, bufferSize);

    // Set font: 8x8 px square cells -> each character looks like a pixel
    CONSOLE_FONT_INFOEX fontInfo  = {};
    fontInfo.cbSize               = sizeof(fontInfo);
    fontInfo.dwFontSize           = { 2, 2 };
    fontInfo.FontFamily           = FF_DONTCARE;
    fontInfo.FontWeight           = FW_NORMAL;
    wcscpy_s(fontInfo.FaceName, L"Consolas");
    SetCurrentConsoleFontEx(console, FALSE, &fontInfo);

    // Expand window to full screen size
    SMALL_RECT windowRect = { 0, 0, SCREEN_W - 1, SCREEN_H - 1 };
    SetConsoleWindowInfo(console, TRUE, &windowRect);

    // Hide cursor
    CONSOLE_CURSOR_INFO cursorInfo = { 1, FALSE };
    SetConsoleCursorInfo(console, &cursorInfo);
}

void RenderFrame(HANDLE console, CHAR_INFO* frameBuffer, float angleX, float angleY)
{
    bool pixels[SCREEN_H][SCREEN_W] = {};

    // 8 vertices of a unit cube
    Vec3 vertices[8] = {
        {-1, -1, -1}, { 1, -1, -1}, { 1,  1, -1}, {-1,  1, -1},
        {-1, -1,  1}, { 1, -1,  1}, { 1,  1,  1}, {-1,  1,  1},
    };

    // 12 edges connecting the vertices
    int edges[12][2] = {
        {0,1},{1,2},{2,3},{3,0},  // front face
        {4,5},{5,6},{6,7},{7,4},  // back face
        {0,4},{1,5},{2,6},{3,7},  // connecting edges
    };

    // Project all 8 vertices to 2D screen coordinates
    int projX[8], projY[8];
    for (int i = 0; i < 8; i++)
    {
        Vec3 rotated = Rotate(vertices[i], angleX, angleY);
        Project(rotated, projX[i], projY[i]);
    }

    // Draw each edge as a line of pixels
    for (auto& edge : edges)
        DrawLine(pixels, projX[edge[0]], projY[edge[0]], projX[edge[1]], projY[edge[1]]);

    // Fill the CHAR_INFO frame buffer:
    // lit pixel  -> full block character (U+2588) with white color
    // dark pixel -> space with black color
    for (int y = 0; y < SCREEN_H; y++)
        for (int x = 0; x < SCREEN_W; x++)
        {
            frameBuffer[y * SCREEN_W + x].Char.UnicodeChar = pixels[y][x] ? 0x2588 : L' ';
            frameBuffer[y * SCREEN_W + x].Attributes       = pixels[y][x] ? 0x000F : 0x0000;
        }

    COORD      bufferSize  = { SCREEN_W, SCREEN_H };
    COORD      bufferCoord = { 0, 0 };
    SMALL_RECT writeRegion = { 0, 0, SCREEN_W - 1, SCREEN_H - 1 };
    WriteConsoleOutputW(console, frameBuffer, bufferSize, bufferCoord, &writeRegion);
}

int main()
{
    HANDLE console = GetStdHandle(STD_OUTPUT_HANDLE);
    InitConsole(console);

    CHAR_INFO* frameBuffer = new CHAR_INFO[SCREEN_W * SCREEN_H];

    float angleX = 0.0f;
    float angleY = 0.0f;

    while (true)
    {
        RenderFrame(console, frameBuffer, angleX, angleY);

        angleX += 0.02f;
        angleY += 0.03f;

        Sleep(33); // ~30 fps
    }

    delete[] frameBuffer;
}

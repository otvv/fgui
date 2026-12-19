#if defined(_WIN32)

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>

extern int FguiDemoMain();

int WINAPI wWinMain(HINSTANCE, HINSTANCE, PWSTR, int)
{
  return FguiDemoMain();
}

#endif
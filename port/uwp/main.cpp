#include <windows.h>
extern "C" __declspec(dllimport) void cof_run();
int __stdcall wWinMain(HINSTANCE, HINSTANCE, PWSTR, int) { cof_run(); return 0; }

// main.cpp - entry point of the Dota 2 Mod Launcher.
#include <windows.h>

#include <string>

#include "app.hpp"

int WINAPI wWinMain(HINSTANCE instance, HINSTANCE, PWSTR, int)
{
    const std::wstring commandLine = GetCommandLineW();
    const bool selfTest = commandLine.find(L"--selftest") != std::wstring::npos;

    LauncherApp app;
    if (!app.Initialize(instance, 1560, 940, selfTest))
    {
        MessageBoxW(nullptr, L"Could not create the Direct3D 11 window.", L"Dota 2 Mod Launcher", MB_ICONERROR);
        return 1;
    }

    if (selfTest)
    {
        const int result = app.RunSelfTest();
        app.Shutdown();
        return result;
    }

    while (app.Frame())
    {
    }

    app.Shutdown();
    return 0;
}

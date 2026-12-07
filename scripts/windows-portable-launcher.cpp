#include <windows.h>
#include <string>

// Preserve the runtime's native-prototype/bin layout while offering one entry point.
int WINAPI wWinMain(HINSTANCE, HINSTANCE, PWSTR arguments, int) {
    wchar_t module[32768];
    const DWORD length = GetModuleFileNameW(nullptr, module, 32768);
    if (!length || length >= 32768) return 1;
    const std::wstring path(module, length);
    const std::wstring folder = path.substr(0, path.find_last_of(L"\\/")) + L"\\native-prototype\\bin";
    const std::wstring executable = folder + L"\\tanktics-menu.exe";
    std::wstring command = L"\"" + executable + L"\"";
    if (arguments && *arguments) command += L" " + std::wstring(arguments);
    STARTUPINFOW start{};
    start.cb = sizeof(start);
    PROCESS_INFORMATION process{};
    if (!CreateProcessW(executable.c_str(), command.data(), nullptr, nullptr, FALSE, 0,
                        nullptr, folder.c_str(), &start, &process)) {
        MessageBoxW(nullptr, L"Extract the entire Tanktics ZIP before opening Tanktics.exe.",
                    L"Tanktics", MB_OK | MB_ICONERROR);
        return 1;
    }
    CloseHandle(process.hThread);
    WaitForSingleObject(process.hProcess, INFINITE);
    DWORD result = 1;
    GetExitCodeProcess(process.hProcess, &result);
    CloseHandle(process.hProcess);
    return static_cast<int>(result);
}

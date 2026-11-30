#include "app.h"

#include <vector>

namespace pomodorolockcpp {

// Runs a command without flashing a console window and captures stdout/stderr
// plus the process exit code.
bool RunHiddenCommand(const std::wstring& cmdLine, std::string& output,
                      DWORD& exitCode) {
    output.clear();
    exitCode = 1;

    SECURITY_ATTRIBUTES attributes{};
    attributes.nLength = sizeof(attributes);
    attributes.bInheritHandle = TRUE;
    HANDLE readPipe = nullptr;
    HANDLE writePipe = nullptr;
    if (!CreatePipe(&readPipe, &writePipe, &attributes, 0)) return false;
    SetHandleInformation(readPipe, HANDLE_FLAG_INHERIT, 0);

    STARTUPINFOW startup{};
    startup.cb = sizeof(startup);
    startup.dwFlags = STARTF_USESTDHANDLES | STARTF_USESHOWWINDOW;
    startup.wShowWindow = SW_HIDE;
    startup.hStdOutput = writePipe;
    startup.hStdError = writePipe;
    PROCESS_INFORMATION process{};
    std::vector<wchar_t> command(cmdLine.begin(), cmdLine.end());
    command.push_back(L'\0');

    const BOOL started = CreateProcessW(
        nullptr, command.data(), nullptr, nullptr, TRUE, CREATE_NO_WINDOW,
        nullptr, nullptr, &startup, &process);
    CloseHandle(writePipe);
    if (!started) {
        CloseHandle(readPipe);
        return false;
    }

    char buffer[512];
    DWORD bytesRead = 0;
    while (ReadFile(readPipe, buffer, sizeof(buffer), &bytesRead, nullptr) &&
           bytesRead > 0) {
        output.append(buffer, bytesRead);
    }
    WaitForSingleObject(process.hProcess, INFINITE);
    GetExitCodeProcess(process.hProcess, &exitCode);
    CloseHandle(process.hProcess);
    CloseHandle(process.hThread);
    CloseHandle(readPipe);
    return true;
}

std::string RunHiddenSmiCommand(const std::wstring& cmdLine) {
    std::string output;
    DWORD exitCode = 1;
    RunHiddenCommand(cmdLine, output, exitCode);
    return output;
}

}  // namespace pomodorolockcpp

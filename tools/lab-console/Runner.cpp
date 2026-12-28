#include "Runner.h"
#include <Windows.h>
#include <shellapi.h>
#include <stdexcept>
namespace LabConsole
{
using namespace std;
namespace fs = std::filesystem;
namespace
{
struct Handle
{
    HANDLE value = nullptr;
    ~Handle()
    {
        reset();
    }
    void reset()
    {
        if (value)
            CloseHandle(value);
        value = nullptr;
    }
};
wstring command_line(const fs::path &exe, const string &args)
{
    return L"\"" + exe.wstring() + L"\"" +
           (args.empty() ? L"" : L" " + from_utf8(args).wstring());
}
} // namespace
Runner::Result Runner::capture(const fs::path &exe, const string &args,
                               unsigned timeout_ms)
{
    SECURITY_ATTRIBUTES security{sizeof(security), nullptr, TRUE};
    Handle read, write;
    if (!CreatePipe(&read.value, &write.value, &security, 0) ||
        !SetHandleInformation(read.value, HANDLE_FLAG_INHERIT, 0))
        throw runtime_error("검사 출력을 연결하지 못했습니다.");
    STARTUPINFOW startup{};
    startup.cb = sizeof(startup);
    startup.dwFlags = STARTF_USESTDHANDLES;
    startup.hStdOutput = startup.hStdError = write.value;
    PROCESS_INFORMATION info{};
    auto command = command_line(exe, args);
    if (!CreateProcessW(exe.c_str(), command.data(), nullptr, nullptr, TRUE,
                        CREATE_NO_WINDOW, nullptr, exe.parent_path().c_str(), &startup,
                        &info))
        throw runtime_error("검사 프로그램을 실행하지 못했습니다: " +
                            to_utf8(exe.filename()));
    Handle process{info.hProcess}, thread{info.hThread};
    write.reset();
    Result result;
    const auto start = GetTickCount64();
    const auto drain = [&]() {
        DWORD available = 0;
        while (PeekNamedPipe(read.value, nullptr, 0, nullptr, &available, nullptr) &&
               available)
        {
            char buffer[4096];
            DWORD size = 0;
            if (!ReadFile(read.value, buffer, sizeof(buffer), &size, nullptr) || !size)
                break;
            if (result.output.size() < 64 * 1024)
                result.output.append(buffer, size);
        }
    };
    while (WaitForSingleObject(process.value, 20) == WAIT_TIMEOUT)
    {
        drain();
        if (GetTickCount64() - start > timeout_ms)
        {
            result.timed_out = true;
            TerminateProcess(process.value, 1);
            WaitForSingleObject(process.value, 5000);
            break;
        }
    }
    drain();
    DWORD code = 1;
    GetExitCodeProcess(process.value, &code);
    result.exit_code = static_cast<int>(code);
    return result;
}
void Runner::launch(const fs::path &exe)
{
    STARTUPINFOW startup{};
    startup.cb = sizeof(startup);
    PROCESS_INFORMATION info{};
    auto command = command_line(exe, {});
    if (!CreateProcessW(exe.c_str(), command.data(), nullptr, nullptr, FALSE,
                        CREATE_NO_WINDOW, nullptr, exe.parent_path().c_str(), &startup,
                        &info))
        throw runtime_error("실행하지 못했습니다: " + to_utf8(exe.filename()));
    CloseHandle(info.hThread);
    CloseHandle(info.hProcess);
}
void Runner::open(const wstring &target)
{
    if (reinterpret_cast<INT_PTR>(ShellExecuteW(nullptr, L"open", target.c_str(), nullptr,
                                                nullptr, SW_SHOWNORMAL)) <= 32)
        throw runtime_error("열지 못했습니다.");
}
Record Runner::check(const Catalog &catalog, const Item &item)
{
    Record record;
    record.set("time", local_time());
    record.set("item", item.id);
    record.set("version", item.version);
    record.set("build", item.fingerprint);
    bool passed = !item.tests.empty();
    int index = 0;
    for (const auto &test : item.tests)
    {
        const auto key = "test" + to_string(++index);
        record.set(key + "_command", test.exe + ' ' + test.args);
        record.set(key + "_expected",
                   "exit 0" + (test.expect.empty() ? "" : " + \"" + test.expect + '"'));
        try
        {
            const auto result = capture(catalog.resolve(test.exe), test.args);
            const bool ok =
                !result.timed_out && result.exit_code == 0 &&
                (test.expect.empty() || result.output.find(test.expect) != string::npos);
            passed &= ok;
            record.set(key + "_result", ok ? "pass" : "fail");
            record.set(key + "_exit", result.timed_out ? "timeout"
                                                       : to_string(result.exit_code));
            auto output = result.output.substr(0, 2000);
            while (!output.empty() && (output.back() == '\n' || output.back() == '\r'))
                output.pop_back();
            record.set(key + "_output", output);
        }
        catch (const exception &e)
        {
            passed = false;
            record.set(key + "_result", "fail");
            record.set(key + "_output", e.what());
        }
    }
    record.set("result", passed ? "pass" : "fail");
    return record;
}
} // namespace LabConsole

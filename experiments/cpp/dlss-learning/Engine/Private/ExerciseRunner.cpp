#include "ExerciseRunner.h"

#include <fstream>
#include <iterator>
#include <stdexcept>
#include <cmath>

namespace Engine
{
namespace
{
string read_text(const filesystem::path &path)
{
    ifstream stream(path, ios::binary);
    string result(65536, '\0');
    stream.read(result.data(), static_cast<streamsize>(result.size()));
    result.resize(static_cast<size_t>(stream.gcount()));
    return result;
}
} // namespace

ExerciseRunner::~ExerciseRunner()
{
    cancel();
}

void ExerciseRunner::initialize(const filesystem::path &directory)
{
    m_directory = directory;
    wchar_t local_data[32768]{};
    const auto length = GetEnvironmentVariableW(L"LOCALAPPDATA", local_data, 32768);
    if (!length || length >= 32768)
        throw runtime_error("LOCALAPPDATA를 확인하지 못했습니다.");
    m_draft_directory = filesystem::path(local_data) / "DlssMuseum" / "exercises";
    filesystem::create_directories(m_draft_directory);
}

string ExerciseRunner::load_code(int room) const
{
    const auto draft = m_draft_directory / ("room-" + to_string(room) + ".cpp");
    if (filesystem::exists(draft))
        return read_text(draft);
    return read_text(m_directory / "Exercises" / ("room-" + to_string(room) + ".cpp"));
}

bool ExerciseRunner::save_code(int room, const string &code)
{
    const auto path = m_draft_directory / ("room-" + to_string(room) + ".cpp");
    const auto temporary = filesystem::path(path.wstring() + L".tmp");
    {
        ofstream stream(temporary, ios::binary | ios::trunc);
        stream << code;
        if (!stream)
        {
            m_report = "코드를 저장하지 못했습니다.";
            return false;
        }
    }
    if (!MoveFileExW(temporary.c_str(), path.c_str(), MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH))
    {
        m_report = "코드를 교체 저장하지 못했습니다.";
        return false;
    }
    return true;
}

bool ExerciseRunner::start(int room, const string &code, const vector<array<float, 6>> &inputs)
try
{
    if (running())
        return false;
    m_passed = false;
    m_finished = false;
    m_output.clear();
    m_room = room;
    m_report = "C++ 컴파일과 테스트를 실행하고 있습니다...";
    if (room < 0 || room > 2 || inputs.size() != 128 * 72 || !save_code(room, code))
        return false;
    m_run_directory =
        m_draft_directory / "runs" / (to_string(GetCurrentProcessId()) + "-" + to_string(GetTickCount64()));
    filesystem::create_directories(m_run_directory);
    filesystem::copy_file(m_directory / "Exercises" / "Harness.cpp", m_run_directory / "Harness.cpp");
    {
        ofstream student(m_run_directory / "student.cpp", ios::binary);
        student << code;
        ofstream data(m_run_directory / "input.bin", ios::binary);
        data.write(reinterpret_cast<const char *>(inputs.data()),
                   static_cast<streamsize>(inputs.size() * sizeof(inputs[0])));
        if (!student || !data)
        {
            m_report = "실행 입력을 저장하지 못했습니다.";
            return false;
        }
    }
    m_job = CreateJobObjectW(nullptr, nullptr);
    JOBOBJECT_EXTENDED_LIMIT_INFORMATION limits{};
    limits.BasicLimitInformation.LimitFlags = JOB_OBJECT_LIMIT_KILL_ON_JOB_CLOSE;
    if (!m_job || !SetInformationJobObject(m_job, JobObjectExtendedLimitInformation, &limits, sizeof(limits)))
    {
        cancel();
        m_report = "검사 프로세스를 준비하지 못했습니다.";
        return false;
    }
    wchar_t system_directory[MAX_PATH]{};
    GetSystemDirectoryW(system_directory, MAX_PATH);
    const auto powershell = filesystem::path(system_directory) / "WindowsPowerShell" / "v1.0" / "powershell.exe";
    wstring command = L"\"" + powershell.wstring() + L"\" -NoProfile -NonInteractive -ExecutionPolicy Bypass -File \"" +
                      (m_directory / "Run-Exercise.ps1").wstring() + L"\" -Workspace \"" + m_run_directory.wstring() +
                      L"\" -Room " + to_wstring(room);
    SECURITY_ATTRIBUTES security{sizeof(SECURITY_ATTRIBUTES), nullptr, TRUE};
    HANDLE log = CreateFileW((m_run_directory / "compile.log").c_str(), GENERIC_WRITE, FILE_SHARE_READ, &security,
                             CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (log == INVALID_HANDLE_VALUE)
    {
        cancel();
        m_report = "로그 파일을 열지 못했습니다.";
        return false;
    }
    HANDLE input = CreateFileW(L"NUL", GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE, &security, OPEN_EXISTING,
                               FILE_ATTRIBUTE_NORMAL, nullptr);
    if (input == INVALID_HANDLE_VALUE)
    {
        CloseHandle(log);
        cancel();
        m_report = "검사 입력을 준비하지 못했습니다.";
        return false;
    }
    STARTUPINFOW startup{};
    startup.cb = sizeof(startup);
    startup.dwFlags = STARTF_USESTDHANDLES;
    startup.hStdOutput = startup.hStdError = log;
    startup.hStdInput = input;
    PROCESS_INFORMATION process{};
    const bool created =
        CreateProcessW(powershell.c_str(), command.data(), nullptr, nullptr, TRUE, CREATE_NO_WINDOW | CREATE_SUSPENDED,
                       nullptr, m_run_directory.c_str(), &startup, &process) != FALSE;
    CloseHandle(input);
    CloseHandle(log);
    if (!created)
    {
        cancel();
        m_report = "컴파일 프로세스를 실행하지 못했습니다.";
        return false;
    }
    if (!AssignProcessToJobObject(m_job, process.hProcess))
    {
        TerminateProcess(process.hProcess, 1);
        CloseHandle(process.hThread);
        CloseHandle(process.hProcess);
        cancel();
        m_report = "프로세스 수명 관리를 연결하지 못했습니다.";
        return false;
    }
    m_process = process.hProcess;
    m_start_time = GetTickCount64();
    ResumeThread(process.hThread);
    CloseHandle(process.hThread);
    return true;
}
catch (const exception &)
{
    cancel();
    m_report = "실습 파일을 준비하지 못했습니다. 패키지의 Exercises 폴더와 저장 권한을 확인하세요.";
    return false;
}

void ExerciseRunner::poll()
{
    if (!running())
        return;
    if (GetTickCount64() - m_start_time > 60000)
    {
        cancel();
        m_finished = true;
        m_report = "60초 제한을 넘겨 컴파일/검사를 중단했습니다. 작성한 코드는 보존했습니다.";
        return;
    }
    if (WaitForSingleObject(m_process, 0) != WAIT_OBJECT_0)
        return;
    DWORD exit_code = 1;
    GetExitCodeProcess(m_process, &exit_code);
    CloseHandle(m_process);
    m_process = nullptr;
    CloseHandle(m_job);
    m_job = nullptr;
    m_finished = true;
    m_passed = exit_code == 0;
    m_report = read_text(m_run_directory / "compile.log");
    if (m_report.empty())
        m_report = "검사가 종료됐지만 보고서를 읽지 못했습니다.";
    ifstream data(m_run_directory / "output.bin", ios::binary);
    if (data)
    {
        m_output.resize(128 * 72);
        data.read(reinterpret_cast<char *>(m_output.data()), static_cast<streamsize>(m_output.size() * sizeof(float)));
        if (!data || data.peek() != EOF)
        {
            m_output.clear();
            m_passed = false;
        }
        for (float value : m_output)
            if (!isfinite(value))
            {
                m_output.clear();
                m_passed = false;
                break;
            }
    }
    else
        m_passed = false;
}

void ExerciseRunner::cancel()
{
    if (m_process)
    {
        m_report = "검사를 중단했습니다. 저장된 코드는 보존했습니다.";
        m_finished = true;
        m_output.clear();
    }
    if (m_job)
    {
        CloseHandle(m_job);
        m_job = nullptr;
    }
    if (m_process)
    {
        WaitForSingleObject(m_process, 1000);
        CloseHandle(m_process);
        m_process = nullptr;
    }
    m_passed = false;
}
} // namespace Engine

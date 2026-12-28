#pragma once
#include <filesystem>
#include <string>
namespace LabConsole
{
// 임시 폴더에 작은 항목을 만들어 저장, 재시작, 빌드 변경, 경로 차단을 확인한다.
std::string self_test(const std::filesystem::path &executable);
} // namespace LabConsole

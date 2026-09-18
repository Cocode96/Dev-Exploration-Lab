#pragma once
#include "Client_Defines.h"
#include <shlobj.h>  // SHFileOperation

inline std::wstring GetAbsolutePath(const std::string& relativePath)
{
    char buffer[MAX_PATH] = {};
    GetFullPathNameA(relativePath.c_str(), MAX_PATH, buffer, nullptr);
    std::wstring result(buffer, buffer + strlen(buffer));
    return result;
}

inline int ExtractIndex(const std::wstring& file,
    const std::wstring& prefix,
    const std::wstring& mainName)
{
    std::wstring stem = prefix + L"_" + mainName + L"_";
    const size_t stemLen = stem.length();
    const size_t extLen = 5;                    // ".json"

    if (file.size() <= stemLen + extLen) return -1;
    if (file.compare(0, stemLen, stem) != 0)     return -1;
    if (file.substr(file.size() - extLen) != L".json") return -1;

    std::wstring idxStr = file.substr(stemLen, file.size() - stemLen - extLen);
    if (idxStr.empty() || !std::all_of(idxStr.begin(), idxStr.end(), iswdigit))
        return -1;

    return std::stoi(idxStr);
}

// 패턴이 맞으면 0,1,2 … 를 돌려주고, 아니면 -1
inline int ExtractIndex(const wchar_t* fileName, const wchar_t* prefix)
{
    std::wstring wfile(fileName);

    // 1) 확장자 검사
    size_t dot = wfile.rfind(L'.');
    if (dot == std::wstring::npos || _wcsicmp(wfile.c_str() + dot, L".json") != 0)
        return -1;

    // 2) prefix 일치?
    size_t preLen = std::wcslen(prefix);
    if (_wcsnicmp(wfile.c_str(), prefix, preLen) != 0)
        return -1;

    // 3) 마지막 '_' 위치 → Index 부분
    size_t lastUnderscore = wfile.rfind(L'_', dot);
    if (lastUnderscore == std::wstring::npos)
        return -1;

    const wchar_t* numStr = wfile.c_str() + lastUnderscore + 1;
    return _wtoi(numStr);                 // 실패 시 0 반환 → 위 검사를 통과했으니 OK
}

inline int GetNextIndex(const std::wstring& prefix,
    const std::wstring& mainName,
    const std::wstring& folder = L"../Bin/DataFiles/EffectPresets/")
{
    std::wstring search = folder + prefix + L"_" + mainName + L"_*.json";

    WIN32_FIND_DATAW fd{};
    HANDLE hFind = FindFirstFileW(search.c_str(), &fd);
    if (hFind == INVALID_HANDLE_VALUE)           // 첫 파일 없음
        return 0;

    int maxIdx = -1;
    do
    {
        int idx = ExtractIndex(fd.cFileName, prefix, mainName);
        if (idx >= 0) maxIdx = std::max(maxIdx, idx);
    } while (FindNextFileW(hFind, &fd));
    FindClose(hFind);

    return maxIdx + 1;                           // 다음 번호
}

inline std::wstring ExtractMainName(const wchar_t* fileName, const wchar_t* prefix)
{
    std::wstring wfile(fileName);

    size_t preLen = std::wcslen(prefix);
    if (_wcsnicmp(wfile.c_str(), prefix, preLen) != 0)
        return L"";

    // prefix 다음 첫 '_' 위치
    size_t firstUnderscore = wfile.find(L'_', preLen);
    if (firstUnderscore == std::wstring::npos)
        return L"";

    // 마지막 '_' (확장자 앞) 위치
    size_t dot = wfile.rfind(L'.');
    size_t lastUnderscore = wfile.rfind(L'_', dot);
    if (lastUnderscore == std::wstring::npos || lastUnderscore <= firstUnderscore)
        return L"";

    return wfile.substr(firstUnderscore + 1, lastUnderscore - firstUnderscore - 1);
}

inline bool MoveToRecycleBin(const std::string& relPath)
{
    char absPathA[MAX_PATH];
    if (!GetFullPathNameA(relPath.c_str(), MAX_PATH, absPathA, nullptr))
        return false;

    std::wstring absPathW(absPathA, absPathA + strlen(absPathA));
    wchar_t from[MAX_PATH] = {};
    wcsncpy_s(from, absPathW.c_str(), MAX_PATH - 1);
    from[wcslen(from) + 1] = L'\0'; // double-null-terminate

    SHFILEOPSTRUCTW fileOp = {};
    fileOp.wFunc = FO_DELETE;
    fileOp.pFrom = from;
    fileOp.fFlags = FOF_ALLOWUNDO | FOF_NOCONFIRMATION | FOF_SILENT;

    return SHFileOperationW(&fileOp) == 0;
}

inline void DrawEasePreview(EaseType type, ImVec2 size)
{
    ImDrawList* drawList = ImGui::GetWindowDrawList();
    ImVec2 pos = ImGui::GetCursorScreenPos();

    ImU32 color = IM_COL32(255, 200, 80, 255);
    ImVec2 start = pos;
    ImVec2 end = ImVec2(pos.x + size.x, pos.y + size.y);

    // 배경
    drawList->AddRectFilled(start, end, IM_COL32(40, 40, 40, 180), 4.0f);
    drawList->AddRect(start, end, IM_COL32(80, 80, 80, 200), 4.0f);

    // 이징 곡선 그리기
    const int resolution = 50;
    for (int i = 0; i < resolution - 1; ++i)
    {
        float t0 = i / float(resolution - 1);
        float t1 = (i + 1) / float(resolution - 1);

        float y0 = AnimationCurve::ApplyEasing(type, t0);
        float y1 = AnimationCurve::ApplyEasing(type, t1);

        ImVec2 p0 = ImVec2(pos.x + t0 * size.x, pos.y + (1.0f - y0) * size.y);
        ImVec2 p1 = ImVec2(pos.x + t1 * size.x, pos.y + (1.0f - y1) * size.y);

        drawList->AddLine(p0, p1, color, 2.0f);
    }

    ImGui::Dummy(size); // 공간 차지용
}

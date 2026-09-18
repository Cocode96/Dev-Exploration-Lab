#pragma once
#include "Engine_Defines.h"
#include "Client_Defines.h"

namespace Client
{
    // wstring <-> string
    inline string WStringToString(const _wstring& wstr)
    {
        _int size_needed = WideCharToMultiByte(CP_UTF8, 0, wstr.c_str(), -1, nullptr, 0, nullptr, nullptr);
        string result(size_needed, 0);
        WideCharToMultiByte(CP_UTF8, 0, wstr.c_str(), -1, &result[0], size_needed, nullptr, nullptr);
        return result;
    }

    inline _wstring StringToWString(const string& str)
    {
        _int size_needed = MultiByteToWideChar(CP_UTF8, 0, str.c_str(), -1, nullptr, 0);
        _wstring result(size_needed, 0);
        MultiByteToWideChar(CP_UTF8, 0, str.c_str(), -1, &result[0], size_needed);
        return result;
    }

    // clamp
    inline _float Clamp(_float value, _float minVal, _float maxVal)
    {
        return (value < minVal) ? minVal : (value > maxVal) ? maxVal : value;
    }

    // Rnadom
    template <typename T>
    inline T RandomRange(T min, T max)
    {
        static std::random_device rd;
        static std::mt19937 gen(rd());

        if constexpr (std::is_integral<T>::value)
        {
            std::uniform_int_distribution<T> dist(min, max);
            return dist(gen);
        }
        else if constexpr (std::is_floating_point<T>::value)
        {
            std::uniform_real_distribution<T> dist(min, max);
            return dist(gen);
        }
        else
        {
            static_assert(std::is_same_v<T, void>, "Unsupported type for RandomRange.");
        }
    }

    // Radian <-> Degree
    inline float RadianToDegree(float radian) { return radian * (180.f / XM_PI); }
    inline float DegreeToRadian(float degree) { return degree * (XM_PI / 180.f); }

    // 불필요한 문자를 제거
    inline void CleanWString(std::wstring& str)
    {
        // 1. 널 문자 제거
        str.erase(std::remove(str.begin(), str.end(), L'\0'), str.end());

        // 2. 선행/후행 공백 문자 제거
        const auto isSpace = [](wchar_t c) {
            return c == L' ' || c == L'\t' || c == L'\n' || c == L'\r';
            };

        // 앞쪽 공백 제거
        str.erase(str.begin(), std::find_if(str.begin(), str.end(), [&](wchar_t c) {
            return !isSpace(c);
            }));

        // 뒤쪽 공백 제거
        str.erase(std::find_if(str.rbegin(), str.rend(), [&](wchar_t c) {
            return !isSpace(c);
            }).base(), str.end());
    }

    inline void CleanString(std::string& str)
    {
        str.erase(std::find(str.begin(), str.end(), '\0'), str.end());
        str.erase(0, str.find_first_not_of(" \t\r\n"));
        str.erase(str.find_last_not_of(" \t\r\n") + 1);
    }

    inline _float2 WorldToScreen(
        const _vector& worldPos,
        const _float3& offset,
        const _matrix& view,
        const _matrix& proj,
        _uint winWidth,
        _uint winHeight)
    {
        _vector pos = XMVectorAdd(worldPos, XMLoadFloat3(&offset));
        _vector screen = XMVector3Project(pos, 0, 0, static_cast<float>(winWidth), static_cast<float>(winHeight), 0.f, 1.f,
            proj,
            view,
            XMMatrixIdentity());
        return { XMVectorGetX(screen), XMVectorGetY(screen) };
    }

    inline const _float4x4 float4x4_identity()
    {
        return _float4x4(1.f, 0.f, 0.f, 0.f,
            0.f, 1.f, 0.f, 0.f,
            0.f, 0.f, 1.f, 0.f,
            0.f, 0.f, 0.f, 1.f);
    }
}

#include <commdlg.h>
#pragma comment(lib, "Shlwapi.lib")
#include <shlwapi.h>
#include <shlobj.h>

inline std::wstring Select_SaveFilePath(void)
{
    wchar_t currentDir[MAX_PATH];
    GetCurrentDirectory(MAX_PATH, currentDir);

    OPENFILENAME ofn;
    wchar_t szFile[260] = { 0 };
    ZeroMemory(&ofn, sizeof(ofn));
    ofn.lStructSize = sizeof(ofn);
    ofn.hwndOwner = nullptr;
    ofn.lpstrFile = szFile;
    ofn.nMaxFile = sizeof(szFile);
    //ofn.lpstrFilter = L"All Files\0*.*\0Text Files\0*.TXT\0";
    ofn.lpstrFilter = L"All File(*.*)|*.*||";
    ofn.nFilterIndex = 1;
    ofn.Flags = OFN_PATHMUSTEXIST | OFN_OVERWRITEPROMPT;


    wchar_t initialDirectory[260] = { 0 };
    GetCurrentDirectory(MAX_PATH, initialDirectory);
    //PathRemoveFileSpec(initialDirectory);
    //lstrcat(initialDirectory, L"\\Data");
    ofn.lpstrInitialDir = initialDirectory;

    if (GetSaveFileName(&ofn))
    {
        std::wstring selected = ofn.lpstrFile;

        SetCurrentDirectory(currentDir);
        return selected;
    }
    SetCurrentDirectory(currentDir);
    return std::wstring();
}

inline std::wstring Select_LoadFilePath(void)
{
    wchar_t currentDir[MAX_PATH];
    GetCurrentDirectory(MAX_PATH, currentDir);

    OPENFILENAME ofn;
    ZeroMemory(&ofn, sizeof(ofn));

    wchar_t szFile[260] = { 0 };
    ofn.lStructSize = sizeof(ofn);
    ofn.hwndOwner = nullptr;
    ofn.lpstrFile = szFile;
    ofn.nMaxFile = sizeof(szFile);
    //ofn.lpstrFilter = L"All Files\0*.*\0Text Files\0*.TXT\0";
    ofn.lpstrFilter = L"All File(*.*)|*.*||";
    ofn.nFilterIndex = 1;
    ofn.Flags = OFN_PATHMUSTEXIST | OFN_FILEMUSTEXIST;


    wchar_t initialDirectory[260] = { 0 };
    GetCurrentDirectory(MAX_PATH, initialDirectory);
    PathRemoveExtension(initialDirectory);
    ofn.lpstrInitialDir = initialDirectory;

    if (GetOpenFileName(&ofn))
    {
        std::wstring selected = ofn.lpstrFile;

        SetCurrentDirectory(currentDir);
        return selected;
    }
    SetCurrentDirectory(currentDir);
    return std::wstring();
}

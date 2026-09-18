#include "EffectImageLibrary.h"
#include "GameInstance.h"
#include "Texture.h"
#include "ImGui_Manager.h"

#if defined(_DEBUG) || defined(EFFECT_TOOL)

HRESULT CEffectImageLibrary::Ready_All_EffectTexture()
{
#pragma region Multi Texture
    std::wstring multiFolderPath = (m_ProjectRoot / "FX_Multi_Texture").wstring() + L"/";
    std::wstring multiSearchPattern = multiFolderPath + L"*.dds";

    WIN32_FIND_DATA multiFindData;
    HANDLE hMultiFind = FindFirstFile(multiSearchPattern.c_str(), &multiFindData);

    std::map<std::wstring, int> multiTextureGroups;

    if (hMultiFind != INVALID_HANDLE_VALUE)
    {
        do
        {
            if (!(multiFindData.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY))
            {
                std::wstring fileName = multiFindData.cFileName;

                size_t lastUnderscore = fileName.find_last_of(L'_');
                size_t dotPos = fileName.find_last_of(L'.');

                if (lastUnderscore != std::wstring::npos && dotPos != std::wstring::npos && lastUnderscore < dotPos)
                {
                    std::wstring prefix = fileName.substr(0, lastUnderscore);
                    ++multiTextureGroups[prefix];
                }
            }
        } while (FindNextFile(hMultiFind, &multiFindData));
        FindClose(hMultiFind);
    }

    for (const auto& [prefix, count] : multiTextureGroups)
    {
        std::wstring fullPattern = multiFolderPath + prefix + L"_%d.dds";
        std::wstring tag = L"Prototype_Component_EffectTexture_" + prefix;

        // 중복 등록 방지
        if (CGameInstance::GetInstance()->Is_Prototype_Registered(tag, LEVEL_STATIC))
            continue;

        if (FAILED(CGameInstance::GetInstance()->Add_Prototype(
            LEVEL_STATIC, tag.c_str(),
            CTexture::Create(CImGui_Manager::GetInstance()->Get_Device(), CImGui_Manager::GetInstance()->Get_Context(), fullPattern.c_str(), count))))
        {
            CGameInstance::GetInstance()->Add_DebugMessage("[MultiTex] Failed to register: " + To_String(tag));
        }
    }
#pragma endregion

#pragma region SpriteSheet Texture
    std::wstring spriteFolderPath = (m_ProjectRoot / "FX_Sprite_Sheet").wstring() + L"/";
    std::wstring spriteSearchPattern = spriteFolderPath + L"*.dds";

    WIN32_FIND_DATA spriteFindData;
    HANDLE hSpriteFind = FindFirstFile(spriteSearchPattern.c_str(), &spriteFindData);

    if (hSpriteFind != INVALID_HANDLE_VALUE)
    {
        do
        {
            if (!(spriteFindData.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY))
            {
                std::wstring fileName = spriteFindData.cFileName;
                std::wstring texName = fileName.substr(0, fileName.find_last_of(L'.'));
                std::wstring tag = L"Prototype_Component_EffectTexture_" + texName;
                std::wstring fullPath = spriteFolderPath + fileName;

                // 중복 등록 방지
                if (CGameInstance::GetInstance()->Is_Prototype_Registered(tag, LEVEL_STATIC))
                    continue;

                if (FAILED(CGameInstance::GetInstance()->Add_Prototype(LEVEL_STATIC, tag.c_str(),
                    CTexture::Create(CImGui_Manager::GetInstance()->Get_Device(), CImGui_Manager::GetInstance()->Get_Context(), fullPath.c_str()))))
                {
                    CGameInstance::GetInstance()->Add_DebugMessage("Failed to register texture: " + To_String(tag));
                }
            }
        } while (FindNextFile(hSpriteFind, &spriteFindData));
        FindClose(hSpriteFind);
    }
    else
    {
        CGameInstance::GetInstance()->Add_DebugMessage("Failed to open texture folder: " + To_String(spriteFolderPath));
    }
#pragma endregion

    return S_OK;
}

void CEffectImageLibrary::Ready_Texture()
{
    if (FAILED(Ready_All_EffectTexture()))
        return;
    auto game = CGameInstance::GetInstance();
    for (const char* folder : { "FX_Sprite_Sheet", "FX_Multi_Texture" })
    {
        std::error_code error;
        std::filesystem::directory_iterator iterator(m_ProjectRoot / folder, error);
        if (error) continue;
        for (const auto& entry : iterator)
        {
            if (!entry.is_regular_file(error) || entry.path().extension() != L".dds") continue;
            wstring name = entry.path().stem().wstring();
            if (string(folder) == "FX_Multi_Texture")
            {
                const auto separator = name.find_last_of(L'_');
                if (separator == wstring::npos || name.substr(separator + 1) != L"0") continue;
                name = name.substr(0, separator);
            }
            const wstring tag = L"Prototype_Component_EffectTexture_" + name;
            if (m_TexturePreviews.count(tag) || !game->Is_Prototype_Registered(tag, LEVEL_STATIC)) continue;
            const auto texture = static_pointer_cast<CTexture>(game->Clone_Prototype(PROTOTYPE::PROTOTYPE_COMPONENT, LEVEL_STATIC, tag));
            if (!texture || !texture->Get_SRV()) continue;
            m_vecTexturePrototypeTags.push_back(tag);
            m_vecTextureFilePath.push_back(entry.path().wstring());
            m_TexturePreviews[tag] = texture->Get_SRV();
            if (string(folder) == "FX_Sprite_Sheet")
            {
                m_vecMeshTexturePrototypeTags.push_back(tag);
                m_vecMeshTextureFilePaths.push_back(entry.path().wstring());
            }
        }
    }
}
#endif

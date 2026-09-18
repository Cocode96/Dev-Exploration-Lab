#pragma once
#include "Client_Defines.h"
#include "imgui.h"
#include <filesystem>

BEGIN(Client)
#if defined(_DEBUG) || defined(EFFECT_TOOL)
class CEffectImageLibrary final
{
public:
    void Initialize();
    void Render(const char* target = "texture");
    void Render_Toolbar();
    void Release();
    void Import_Files(const vector<wstring>& files);
    bool Consume_Selection(wstring& tag);
    void Open_FolderDialog();
    static bool Accept_TextureDrop(wstring& tag);
    static void Begin_TextureDrag(const wstring& tag);
    const vector<wstring>& Get_Tags() const { return m_vecTexturePrototypeTags; }
    const vector<wstring>& Get_Paths() const { return m_vecTextureFilePath; }
    const vector<wstring>& Get_MeshTags() const { return m_vecMeshTexturePrototypeTags; }
    const vector<wstring>& Get_MeshPaths() const { return m_vecMeshTextureFilePaths; }
    unordered_map<wstring, ComPtr<ID3D11ShaderResourceView>>& Get_Previews() { return m_TexturePreviews; }
    const std::filesystem::path& Get_ProjectRoot() const { return m_ProjectRoot; }
    const std::filesystem::path& Get_CurrentDirectory() const { return m_CurrentDirectory; }
    size_t Get_VisibleCount() const { return m_Entries.size(); }

private:
    struct IMAGE_ENTRY
    {
        std::filesystem::path path;
        bool directory = false;
    };
    struct REGISTERED_IMAGE
    {
        wstring tag;
        std::filesystem::path path;
        bool imported = false;
    };
    HRESULT Ready_All_EffectTexture();
    void Ready_Texture();
    void Load_Catalog();
    void Save_Catalog();
    void Read_Directory(const std::filesystem::path& path);
    void Set_Root(const std::filesystem::path& path);
    void Save_BrowserSettings();
    void Render_Images();
    void Render_Breadcrumb();
    void Render_Selection(const char* target);
    void Create_Folder();
    ComPtr<ID3D11ShaderResourceView> Load_Thumbnail(const std::filesystem::path& path);
    bool Register_Image(const std::filesystem::path& path, const wstring& tag, bool imported);
    bool Select_Texture(const std::filesystem::path& path);
    wstring Find_Tag(const std::filesystem::path& path) const;
    static bool Is_Image(const std::filesystem::path& path);
    static bool Is_Within(const std::filesystem::path& path, const std::filesystem::path& root);
    static wstring Make_Tag(const std::filesystem::path& path);

private:
    vector<wstring> m_vecTexturePrototypeTags;
    vector<wstring> m_vecTextureFilePath;
    vector<wstring> m_vecMeshTexturePrototypeTags;
    vector<wstring> m_vecMeshTextureFilePaths;
    unordered_map<wstring, ComPtr<ID3D11ShaderResourceView>> m_TexturePreviews;
    unordered_map<wstring, ComPtr<ID3D11ShaderResourceView>> m_Thumbnails;
    vector<REGISTERED_IMAGE> m_RegisteredImages;
    vector<IMAGE_ENTRY> m_Entries;
    std::filesystem::path m_ProjectRoot;
    std::filesystem::path m_BrowseRoot;
    std::filesystem::path m_CurrentDirectory;
    std::filesystem::path m_ImportRoot = L"../Bin/Resources/Textures/EffectTexture/Imported";
    std::filesystem::path m_SelectedPath;
    wstring m_PendingTag;
    string m_Status;
    char m_Search[128] = {};
    char m_NewFolder[128] = {};
    float m_ThumbnailSize = 84.f;
    bool m_bCatalogWritable = true;
};
#endif
END

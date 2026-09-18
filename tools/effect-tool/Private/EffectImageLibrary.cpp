#include "EffectImageLibrary.h"
#include "GameInstance.h"
#include "ImGui_Manager.h"
#include "Texture.h"
#include "Json_Manager.h"
#include <shobjidl.h>
#include <cwctype>

#if defined(_DEBUG) || defined(EFFECT_TOOL)
namespace fs = std::filesystem;

void CEffectImageLibrary::Initialize()
{
    std::error_code error;
    m_ImportRoot = fs::absolute(m_ImportRoot).lexically_normal();
    fs::create_directories(m_ImportRoot, error);
    m_ProjectRoot = m_ImportRoot;
    try
    {
        std::ifstream settings("../Bin/image-source.json");
        if (settings)
        {
            json document;
            settings >> document;
            const fs::path configured = fs::u8path(document.value("projectRoot", string{}));
            if (!configured.empty() && fs::is_directory(configured, error))
                m_ProjectRoot = configured;
        }
    }
    catch (const std::exception&) { m_Status = "Image source settings could not be read."; }
    if (fs::is_directory(m_ProjectRoot, error))
        Ready_Texture();
    else
        m_Status = "Connect the Mabinogi image folder using Images > Open folder.";
    Load_Catalog();
    Set_Root(fs::is_directory(m_ProjectRoot, error) ? m_ProjectRoot : m_ImportRoot);
    if (fs::is_directory(m_ProjectRoot / "FX_Multi_Texture", error))
        Read_Directory(m_ProjectRoot / "FX_Multi_Texture");
}

void CEffectImageLibrary::Release()
{
    m_TexturePreviews.clear();
    m_Thumbnails.clear();
    m_Entries.clear();
    m_RegisteredImages.clear();
}

bool CEffectImageLibrary::Is_Image(const fs::path& path)
{
    wstring extension = path.extension().wstring();
    std::transform(extension.begin(), extension.end(), extension.begin(), towlower);
    return extension == L".dds" || extension == L".png" || extension == L".jpg" ||
        extension == L".jpeg" || extension == L".bmp" || extension == L".tif" || extension == L".tiff";
}

bool CEffectImageLibrary::Is_Within(const fs::path& path, const fs::path& root)
{
    std::error_code error;
    const auto relative = fs::relative(path, root, error);
    return !error && !relative.empty() && !relative.is_absolute() && *relative.begin() != L"..";
}

wstring CEffectImageLibrary::Make_Tag(const fs::path& path)
{
    const string name = fs::absolute(path).lexically_normal().u8string();
    unsigned long long hash = 14695981039346656037ull;
    for (unsigned char value : name)
        hash = (hash ^ value) * 1099511628211ull;
    return L"Prototype_Component_EffectTexture_Browser_" + std::to_wstring(hash);
}

wstring CEffectImageLibrary::Find_Tag(const fs::path& path) const
{
    const auto normalized = fs::absolute(path).lexically_normal();
    for (size_t i = 0; i < m_vecTextureFilePath.size(); ++i)
        if (fs::absolute(m_vecTextureFilePath[i]).lexically_normal() == normalized)
            return m_vecTexturePrototypeTags[i];
    return {};
}

ComPtr<ID3D11ShaderResourceView> CEffectImageLibrary::Load_Thumbnail(const fs::path& path)
{
    const auto key = path.wstring();
    auto existing = m_Thumbnails.find(key);
    if (existing != m_Thumbnails.end())
        return existing->second;
    const auto tag = Find_Tag(path);
    auto registered = m_TexturePreviews.find(tag);
    if (registered != m_TexturePreviews.end())
        return registered->second;
    ComPtr<ID3D11ShaderResourceView> srv;
    auto device = CImGui_Manager::GetInstance()->Get_Device();
    wstring extension = path.extension().wstring();
    std::transform(extension.begin(), extension.end(), extension.begin(), towlower);
    const HRESULT result = extension == L".dds" ?
        CreateDDSTextureFromFile(device.Get(), path.c_str(), nullptr, &srv) :
        CreateWICTextureFromFile(device.Get(), path.c_str(), nullptr, &srv);
    if (FAILED(result))
        srv.Reset();
    m_Thumbnails[key] = srv;
    return srv;
}

bool CEffectImageLibrary::Register_Image(const fs::path& path, const wstring& tag, bool imported)
{
    if (m_TexturePreviews.count(tag))
        return true;
    const auto thumbnail = Load_Thumbnail(path);
    if (!thumbnail)
        return false;
    auto device = CImGui_Manager::GetInstance()->Get_Device();
    auto context = CImGui_Manager::GetInstance()->Get_Context();
    ComPtr<ID3D11Resource> resource;
    ComPtr<ID3D11Texture2D> image;
    thumbnail->GetResource(&resource);
    if (FAILED(resource.As(&image))) return false;
    const auto texture = CTexture::Create(device, context, L"", 0);
    if (!texture || FAILED(texture->Create_SRV(image))) return false;
    auto game = CGameInstance::GetInstance();
    if (!game->Is_Prototype_Registered(tag, LEVEL_STATIC) && FAILED(game->Add_Prototype(LEVEL_STATIC, tag, texture)))
        return false;
    m_TexturePreviews[tag] = texture->Get_SRV();
    m_vecTexturePrototypeTags.push_back(tag);
    m_vecTextureFilePath.push_back(path.wstring());
    m_vecMeshTexturePrototypeTags.push_back(tag);
    m_vecMeshTextureFilePaths.push_back(path.wstring());
    m_RegisteredImages.push_back({ tag, path, imported });
    return true;
}

bool CEffectImageLibrary::Select_Texture(const fs::path& path)
{
    wstring tag = Find_Tag(path);
    if (tag.empty())
    {
        tag = Make_Tag(path);
        if (!Register_Image(path, tag, Is_Within(path, m_ImportRoot)))
        {
            m_Status = "This image could not be loaded as a texture.";
            return false;
        }
        Save_Catalog();
    }
    m_PendingTag = tag;
    m_SelectedPath = path;
    return true;
}

bool CEffectImageLibrary::Consume_Selection(wstring& tag)
{
    if (m_PendingTag.empty())
        return false;
    tag = std::move(m_PendingTag);
    m_PendingTag.clear();
    return true;
}

void CEffectImageLibrary::Load_Catalog()
{
    try
    {
        std::ifstream stream(m_ImportRoot / "catalog.json");
        if (!stream)
            return;
        json catalog;
        stream >> catalog;
        for (const auto& item : catalog.at("images"))
        {
            fs::path path;
            const bool imported = item.value("imported", true);
            if (imported)
            {
                path = fs::u8path(item.at("file").get<string>());
                if (path.is_absolute()) continue;
                path = m_ImportRoot / path;
                if (!Is_Within(path, m_ImportRoot)) continue;
            }
            else
                path = fs::u8path(item.at("source").get<string>());
            std::error_code error;
            if (fs::is_regular_file(path, error))
                Register_Image(path, To_WString(item.at("tag").get<string>()), imported);
        }
    }
    catch (const std::exception&)
    {
        m_bCatalogWritable = false;
        m_Status = "Image catalog is invalid. The original file has been preserved.";
    }
}

void CEffectImageLibrary::Save_Catalog()
{
    if (!m_bCatalogWritable)
        return;
    try
    {
        json catalog = { { "version", 2 }, { "images", json::array() } };
        for (const auto& image : m_RegisteredImages)
        {
            json item = { { "tag", To_String(image.tag) }, { "imported", image.imported } };
            if (image.imported)
                item["file"] = fs::relative(image.path, m_ImportRoot).generic_u8string();
            else
                item["source"] = image.path.u8string();
            catalog["images"].push_back(item);
        }
        const auto temporary = m_ImportRoot / "catalog.json.tmp";
        std::ofstream stream(temporary, std::ios::binary | std::ios::trunc);
        stream << catalog.dump(2);
        stream.close();
        if (!stream || !MoveFileExW(temporary.c_str(), (m_ImportRoot / "catalog.json").c_str(), MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH))
            m_Status = "Could not save the image catalog.";
    }
    catch (const std::exception&) { m_Status = "Could not save the image catalog."; }
}

void CEffectImageLibrary::Save_BrowserSettings()
{
    std::ofstream stream("../Bin/image-source.json");
    stream << json({ { "projectRoot", m_ProjectRoot.u8string() } }).dump(2);
}

void CEffectImageLibrary::Set_Root(const fs::path& path)
{
    std::error_code error;
    if (!fs::is_directory(path, error))
    {
        m_Status = "The selected folder is unavailable.";
        return;
    }
    m_BrowseRoot = fs::absolute(path).lexically_normal();
    Read_Directory(m_BrowseRoot);
}

void CEffectImageLibrary::Read_Directory(const fs::path& path)
{
    std::error_code error;
    fs::directory_iterator iterator(path, error);
    if (error)
    {
        m_Status = "The folder could not be read.";
        return;
    }
    if (m_CurrentDirectory != fs::absolute(path).lexically_normal()) m_Search[0] = '\0';
    m_CurrentDirectory = fs::absolute(path).lexically_normal();
    m_Entries.clear();
    m_Thumbnails.clear();
    m_SelectedPath.clear();
    for (const auto& entry : iterator)
    {
        if (entry.is_directory(error) || (entry.is_regular_file(error) && Is_Image(entry.path())))
            m_Entries.push_back({ entry.path(), entry.is_directory(error) });
        error.clear();
    }
    std::sort(m_Entries.begin(), m_Entries.end(), [](const IMAGE_ENTRY& a, const IMAGE_ENTRY& b) {
        if (a.directory != b.directory) return a.directory;
        return a.path.filename().wstring() < b.path.filename().wstring();
    });
}

void CEffectImageLibrary::Open_FolderDialog()
{
    ComPtr<IFileOpenDialog> dialog;
    if (FAILED(CoCreateInstance(CLSID_FileOpenDialog, nullptr, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&dialog))))
        return;
    DWORD options = 0;
    dialog->GetOptions(&options);
    dialog->SetOptions(options | FOS_PICKFOLDERS | FOS_FORCEFILESYSTEM);
    dialog->SetTitle(L"이펙트 이미지 폴더 선택");
    if (FAILED(dialog->Show(g_hWnd)))
        return;
    ComPtr<IShellItem> item;
    PWSTR path = nullptr;
    if (SUCCEEDED(dialog->GetResult(&item)) && SUCCEEDED(item->GetDisplayName(SIGDN_FILESYSPATH, &path)))
    {
        Set_Root(fs::path(path));
        CoTaskMemFree(path);
    }
}

void CEffectImageLibrary::Render_Toolbar()
{
    if (ImGui::BeginMenu("Images"))
    {
        if (ImGui::MenuItem("Mabinogi project folder")) Set_Root(m_ProjectRoot);
        if (ImGui::MenuItem("Imported images")) Set_Root(m_ImportRoot);
        ImGui::Separator();
        if (ImGui::MenuItem("Open folder...")) Open_FolderDialog();
        if (ImGui::MenuItem("Set current folder as project source"))
        {
            m_ProjectRoot = m_BrowseRoot;
            Save_BrowserSettings();
        }
        if (ImGui::MenuItem("Refresh folder")) Read_Directory(m_CurrentDirectory);
        if (ImGui::MenuItem("Show folder in Explorer"))
            ShellExecuteW(g_hWnd, L"open", m_CurrentDirectory.c_str(), nullptr, nullptr, SW_SHOWNORMAL);
        ImGui::EndMenu();
    }
}

void CEffectImageLibrary::Import_Files(const vector<wstring>& files)
{
    size_t imported = 0, revealed = 0, skipped = 0;
    fs::path last;
    for (const auto& file : files)
    {
        try
        {
            fs::path source = fs::absolute(file).lexically_normal();
            if (fs::is_directory(source)) { Set_Root(source); ++revealed; continue; }
            if (!fs::is_regular_file(source) || !Is_Image(source)) { ++skipped; continue; }
            if (Is_Within(source, m_ProjectRoot) || Is_Within(source, m_BrowseRoot) || Is_Within(source, m_ImportRoot))
            {
                if (Select_Texture(source)) { last = source; ++revealed; }
                else ++skipped;
                continue;
            }
            fs::path destination = m_ImportRoot / source.filename();
            int suffix = 1;
            while (fs::exists(destination))
                destination = m_ImportRoot / (source.stem().wstring() + L"_" + std::to_wstring(suffix++) + source.extension().wstring());
            fs::copy_file(source, destination, fs::copy_options::none);
            const wstring tag = L"Prototype_Component_EffectTexture_Imported_" + destination.filename().wstring();
            if (Register_Image(destination, tag, true))
            {
                ++imported;
                last = destination;
            }
            else { fs::remove(destination); ++skipped; }
        }
        catch (const std::exception&) { ++skipped; }
    }
    if (!last.empty())
    {
        if (Is_Within(last, m_ImportRoot)) Set_Root(m_ImportRoot);
        else if (Is_Within(last, m_ProjectRoot)) Set_Root(m_ProjectRoot);
        Read_Directory(last.parent_path());
        m_SelectedPath = last;
    }
    m_Status = std::to_string(imported) + " imported / " + std::to_string(revealed) + " opened / " + std::to_string(skipped) + " skipped";
    if (imported) Save_Catalog();
}

void CEffectImageLibrary::Create_Folder()
{
    const fs::path name = fs::u8path(m_NewFolder);
    if (name.empty() || name.has_parent_path() || name == "." || name == ".." || string(m_NewFolder).find_first_of("/\\:*?\"<>|") != string::npos)
    {
        m_Status = "Enter a valid folder name.";
        return;
    }
    std::error_code error;
    fs::create_directory(m_CurrentDirectory / name, error);
    m_Status = error ? "Could not create the folder." : "Folder created.";
    m_NewFolder[0] = '\0';
    Read_Directory(m_CurrentDirectory);
}

void CEffectImageLibrary::Render_Breadcrumb()
{
    const bool atRoot = m_CurrentDirectory == m_BrowseRoot;
    ImGui::BeginDisabled(atRoot);
    if (ImGui::Button("Up")) Read_Directory(m_CurrentDirectory.parent_path());
    ImGui::EndDisabled();
    ImGui::SameLine();
    if (ImGui::Button("Root")) Read_Directory(m_BrowseRoot);
    ImGui::SameLine();
    if (ImGui::Button("Refresh")) Read_Directory(m_CurrentDirectory);
    ImGui::SameLine();
    if (ImGui::Button("...##FolderActions")) ImGui::OpenPopup("FolderActions");
    if (ImGui::BeginPopup("FolderActions"))
    {
        if (ImGui::MenuItem("Open another folder...")) Open_FolderDialog();
        if (ImGui::MenuItem("Mabinogi images")) Set_Root(m_ProjectRoot);
        if (ImGui::MenuItem("Imported images")) Set_Root(m_ImportRoot);
        if (ImGui::MenuItem("Show in Explorer")) ShellExecuteW(g_hWnd, L"open", m_CurrentDirectory.c_str(), nullptr, nullptr, SW_SHOWNORMAL);
        ImGui::Separator();
        ImGui::InputTextWithHint("##FolderName", "New folder name", m_NewFolder, IM_ARRAYSIZE(m_NewFolder));
        if (ImGui::Button("Create folder")) { Create_Folder(); ImGui::CloseCurrentPopup(); }
        ImGui::EndPopup();
    }
    ImGui::SameLine();
    std::error_code error;
    const auto relative = fs::relative(m_CurrentDirectory, m_BrowseRoot, error);
    const string current = m_BrowseRoot.filename().u8string() + (atRoot ? "" : " / " + relative.u8string());
    ImGui::SetNextItemWidth(std::max(160.f, ImGui::GetContentRegionAvail().x - 320.f));
    fs::path navigate;
    if (ImGui::BeginCombo("##FolderPath", current.c_str()))
    {
        if (!atRoot && ImGui::Selectable(".. / Parent folder")) navigate = m_CurrentDirectory.parent_path();
        ImGui::SeparatorText("Project folders");
        fs::directory_iterator roots(m_BrowseRoot, error);
        if (!error)
            for (const auto& entry : roots)
                if (entry.is_directory(error))
                    if (ImGui::Selectable(entry.path().filename().u8string().c_str(), entry.path() == m_CurrentDirectory)) navigate = entry.path();
        if (!atRoot)
        {
            ImGui::SeparatorText("Subfolders");
            bool found = false;
            for (const auto& entry : m_Entries)
                if (entry.directory)
                {
                    found = true;
                    if (ImGui::Selectable(entry.path.filename().u8string().c_str())) navigate = entry.path;
                }
            if (!found) ImGui::TextDisabled("No subfolders");
        }
        ImGui::EndCombo();
    }
    if (ImGui::IsItemHovered()) ImGui::SetTooltip("%s", m_CurrentDirectory.u8string().c_str());
    if (!navigate.empty()) Read_Directory(navigate);
    if (ImGui::GetContentRegionAvail().x > 500.f) ImGui::SameLine(ImGui::GetWindowWidth() - 290.f);
    ImGui::SetNextItemWidth(ImGui::GetContentRegionAvail().x - 65.f);
    ImGui::InputTextWithHint("##ImageSearch", "Search this folder", m_Search, IM_ARRAYSIZE(m_Search));
    ImGui::SameLine();
    if (ImGui::Button("Size")) ImGui::OpenPopup("ThumbnailSize");
    if (ImGui::BeginPopup("ThumbnailSize"))
    {
        ImGui::SliderFloat("##Size", &m_ThumbnailSize, 56.f, 160.f, "%.0f px");
        ImGui::EndPopup();
    }
}

void CEffectImageLibrary::Render_Images()
{
    vector<size_t> visible;
    wstring search = To_WString(m_Search);
    std::transform(search.begin(), search.end(), search.begin(), towlower);
    for (size_t i = 0; i < m_Entries.size(); ++i)
    {
        if (m_Entries[i].directory) continue;
        wstring name = m_Entries[i].path.filename().wstring();
        std::transform(name.begin(), name.end(), name.begin(), towlower);
        if (search.empty() || name.find(search) != wstring::npos) visible.push_back(i);
    }
    const int columns = std::max(1, static_cast<int>(ImGui::GetContentRegionAvail().x / (m_ThumbnailSize + 18.f)));
    if (visible.empty()) ImGui::TextDisabled("No images here. Choose a folder from the path menu above.");
    if (ImGui::BeginTable("ImageGrid", columns, ImGuiTableFlags_SizingStretchSame))
    {
        const float rowHeight = m_ThumbnailSize + ImGui::GetTextLineHeight() + ImGui::GetStyle().ItemSpacing.y * 2.f + ImGui::GetStyle().CellPadding.y * 2.f;
        ImGuiListClipper clipper;
        clipper.Begin(static_cast<int>((visible.size() + columns - 1) / columns), rowHeight);
        while (clipper.Step())
        {
            for (int row = clipper.DisplayStart; row < clipper.DisplayEnd; ++row)
            {
                ImGui::TableNextRow(0, rowHeight);
                for (int column = 0; column < columns; ++column)
                {
                    const size_t index = static_cast<size_t>(row * columns + column);
                    if (index >= visible.size()) break;
                    const auto& entry = m_Entries[visible[index]];
                    ImGui::TableSetColumnIndex(column);
                    ImGui::PushID(static_cast<int>(visible[index]));
                    const ImVec2 cursor = ImGui::GetCursorScreenPos();
                    if (ImGui::InvisibleButton("##Item", ImVec2(m_ThumbnailSize, m_ThumbnailSize))) m_SelectedPath = entry.path;
                    const bool hovered = ImGui::IsItemHovered();
                    const bool doubleClick = hovered && ImGui::IsMouseDoubleClicked(ImGuiMouseButton_Left);
                    auto draw = ImGui::GetWindowDrawList();
                    draw->AddRectFilled(cursor, ImVec2(cursor.x + m_ThumbnailSize, cursor.y + m_ThumbnailSize), IM_COL32(25, 28, 30, 255), 6.f);
                    ComPtr<ID3D11ShaderResourceView> srv;
                    {
                        srv = Load_Thumbnail(entry.path);
                        if (srv)
                        {
                            ComPtr<ID3D11Resource> resource;
                            ComPtr<ID3D11Texture2D> texture;
                            srv->GetResource(&resource);
                            D3D11_TEXTURE2D_DESC desc{};
                            if (SUCCEEDED(resource.As(&texture))) texture->GetDesc(&desc);
                            const float scale = (m_ThumbnailSize - 8.f) / static_cast<float>(std::max(1u, std::max(desc.Width, desc.Height)));
                            const ImVec2 size(desc.Width * scale, desc.Height * scale);
                            const ImVec2 minimum(cursor.x + (m_ThumbnailSize - size.x) * .5f, cursor.y + (m_ThumbnailSize - size.y) * .5f);
                            draw->AddImage((ImTextureID)srv.Get(), minimum, ImVec2(minimum.x + size.x, minimum.y + size.y));
                            if (doubleClick) Select_Texture(entry.path);
                            if (ImGui::BeginDragDropSource())
                            {
                                wstring tag = Find_Tag(entry.path);
                                if (tag.empty()) { Select_Texture(entry.path); tag = Find_Tag(entry.path); m_PendingTag.clear(); }
                                if (!tag.empty()) ImGui::SetDragDropPayload("EFFECT_IMAGE", tag.c_str(), (tag.size() + 1) * sizeof(wchar_t));
                                ImGui::TextUnformatted(entry.path.filename().u8string().c_str());
                                ImGui::EndDragDropSource();
                            }
                        }
                    }
                    if (m_SelectedPath == entry.path || hovered)
                        draw->AddRect(cursor, ImVec2(cursor.x + m_ThumbnailSize, cursor.y + m_ThumbnailSize), ImGui::GetColorU32(ImGuiCol_CheckMark), 6.f, 0, 2.f);
                    if (hovered)
                    {
                        ImGui::BeginTooltip();
                        ImGui::TextUnformatted(entry.path.filename().u8string().c_str());
                        ImGui::TextDisabled(entry.directory ? "Double-click to open folder" : "Double-click to apply / drag onto a texture slot");
                        ImGui::EndTooltip();
                    }
                    ImGui::TextUnformatted(entry.path.filename().u8string().c_str());
                    ImGui::PopID();
                }
            }
        }
        ImGui::EndTable();
    }
}

void CEffectImageLibrary::Render_Selection(const char* target)
{
    if (m_SelectedPath.empty())
    {
        const auto count = std::count_if(m_Entries.begin(), m_Entries.end(), [](const IMAGE_ENTRY& entry) { return !entry.directory; });
        ImGui::TextDisabled("%zu images / current folder", static_cast<size_t>(count));
        ImGui::SameLine();
        ImGui::TextDisabled("Double-click an image to apply / drag it onto a texture slot");
        return;
    }
    ImGui::TextUnformatted(m_SelectedPath.filename().u8string().c_str());
    ImGui::SameLine();
    std::error_code error;
    if (fs::is_regular_file(m_SelectedPath, error))
    {
        const string label = target ? string("Apply to ") + target : "Select Point, Quad or Mesh";
        ImGui::BeginDisabled(target == nullptr);
        if (ImGui::Button(label.c_str())) Select_Texture(m_SelectedPath);
        ImGui::EndDisabled();
    }
    else if (ImGui::Button("Open folder")) Read_Directory(m_SelectedPath);
}

void CEffectImageLibrary::Render(const char* target)
{
    if (ImGui::Begin("Images"))
    {
        Render_Breadcrumb();
        ImGui::Separator();
        ImGui::BeginChild("FileGrid", ImVec2(0, m_Status.empty() ? -36.f : -60.f), ImGuiChildFlags_None);
        Render_Images();
        ImGui::EndChild();
        ImGui::Separator();
        Render_Selection(target);
        if (!m_Status.empty()) ImGui::TextWrapped("%s", m_Status.c_str());
    }
    ImGui::End();
}

void CEffectImageLibrary::Begin_TextureDrag(const wstring& tag)
{
    if (ImGui::BeginDragDropSource())
    {
        ImGui::SetDragDropPayload("EFFECT_IMAGE", tag.c_str(), (tag.size() + 1) * sizeof(wchar_t));
        ImGui::TextUnformatted(To_String(tag).c_str());
        ImGui::EndDragDropSource();
    }
}

bool CEffectImageLibrary::Accept_TextureDrop(wstring& tag)
{
    bool accepted = false;
    if (ImGui::BeginDragDropTarget())
    {
        if (const auto* payload = ImGui::AcceptDragDropPayload("EFFECT_IMAGE"))
        {
            if (payload->DataSize >= sizeof(wchar_t) && payload->DataSize % sizeof(wchar_t) == 0)
            {
                const auto* data = static_cast<const wchar_t*>(payload->Data);
                const size_t count = payload->DataSize / sizeof(wchar_t);
                if (data[count - 1] == L'\0') { tag.assign(data, count - 1); accepted = true; }
            }
        }
        ImGui::EndDragDropTarget();
    }
    return accepted;
}
#endif

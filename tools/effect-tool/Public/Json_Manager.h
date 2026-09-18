#pragma once
#include "Base.h"
#include "Client_Defines.h"

#include <json.hpp>
#include <fstream>
#include <shared_mutex>

using json = nlohmann::json;

BEGIN(Engine)
class CGameInstance;
END

BEGIN(Client)
class CJson_Manager final : public CBase
{
    DECLARE_SINGLETON(CJson_Manager)

private:
    CJson_Manager();
public:
    virtual ~CJson_Manager();

public:
    HRESULT Load_Json(const _wstring& strFilePath, json& outJson);
    HRESULT Save_Json(const _wstring& strFilePath, const json& _json);


    void InvalidateCache(const _wstring& strFilePath);
    void Clear_AllCache();

public:

    static HRESULT Save_Bool(const bool& data, const std::string& variableName, nlohmann::json& jsonContainer);
    static HRESULT Save_uInt(const unsigned int& data, const std::string& variableName, nlohmann::json& jsonContainer);
    static HRESULT Save_Int(const int& data, const std::string& variableName, nlohmann::json& jsonContainer);
    static HRESULT Save_Float(const float& data, const std::string& variableName, nlohmann::json& jsonContainer);

    static HRESULT Save_Float2(const DirectX::XMFLOAT2& data, const std::string& variableName, nlohmann::json& jsonContainer);
    static HRESULT Save_Float3(const DirectX::XMFLOAT3& data, const std::string& variableName, nlohmann::json& jsonContainer);
    static HRESULT Save_Float4(const DirectX::XMFLOAT4& data, const std::string& variableName, nlohmann::json& jsonContainer);
    static HRESULT Save_Matrix(const DirectX::XMFLOAT4X4& data, const std::string& variableName, nlohmann::json& jsonContainer);
    static HRESULT Save_Matrix(const DirectX::XMMATRIX& data, const std::string& variableName, nlohmann::json& jsonContainer) { DirectX::XMFLOAT4X4 convertedData; DirectX::XMStoreFloat4x4(&convertedData, data); return Save_Matrix(convertedData, variableName, jsonContainer); }

    static HRESULT Load_Bool(bool& data, const std::string& variableName, const nlohmann::json& jsonContainer);
    static HRESULT Load_uInt(unsigned int& data, const std::string& variableName, const nlohmann::json& jsonContainer);
    static HRESULT Load_Int(int& data, const std::string& variableName, const nlohmann::json& jsonContainer);
    static HRESULT Load_Float(float& data, const std::string& variableName, const nlohmann::json& jsonContainer);
    static HRESULT Load_Float2(DirectX::XMFLOAT2& data, const std::string& variableName, const nlohmann::json& jsonContainer);
    static HRESULT Load_Float3(DirectX::XMFLOAT3& data, const std::string& variableName, const nlohmann::json& jsonContainer);
    static HRESULT Load_Float4(DirectX::XMFLOAT4& data, const std::string& variableName, const nlohmann::json& jsonContainer);
    static HRESULT Load_Matrix(DirectX::XMFLOAT4X4& data, const std::string& variableName, const nlohmann::json& jsonContainer);
    static HRESULT Load_Matrix(DirectX::XMMATRIX& data, const std::string& variableName, const nlohmann::json& jsonContainer) { DirectX::XMFLOAT4X4 preConvertedData; if (FAILED(Load_Matrix(preConvertedData, variableName, jsonContainer))) return E_FAIL; data = DirectX::XMLoadFloat4x4(&preConvertedData); return S_OK; }

    static HRESULT Save_String(const std::string& data, const std::string& variableName, nlohmann::json& jsonContainer);
    static HRESULT Load_String(std::string& data, const std::string& variableName, const nlohmann::json& jsonContainer);

    static HRESULT Save_WString(const std::wstring& data, const std::string& variableName, nlohmann::json& jsonContainer);
    static HRESULT Load_WString(std::wstring& data, const std::string& variableName, const nlohmann::json& jsonContainer);

private:
    unordered_map<_wstring, shared_ptr<json>> m_JsonCache;
    mutable std::shared_mutex m_CacheMutex;
    class CGameInstance* m_pGameInstance = { nullptr };


public:
    unsigned int Release();

};

END

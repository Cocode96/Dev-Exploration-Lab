#include "Json_Manager.h"
#include "GameInstance.h"

IMPLEMENT_SINGLETON_NORELASE(CJson_Manager)

CJson_Manager::CJson_Manager()
    : m_pGameInstance(CGameInstance::GetInstance())
{
}

CJson_Manager::~CJson_Manager()
{
    Release();
}

HRESULT CJson_Manager::Save_Json(const _wstring& strFilePath, const json& _json)
{
    ofstream file(strFilePath);
    if (!file.is_open())
        return E_FAIL;

    file << _json.dump(4);  // 들여쓰기 4칸
    file.close();

    {
        unique_lock<shared_mutex> lock(m_CacheMutex);
        m_JsonCache[strFilePath] = make_shared<json>(_json);
    }
    return S_OK;
}

HRESULT CJson_Manager::Load_Json(const _wstring& strFilePath, json& outJson)
{
    ifstream file(strFilePath);
    try
    {
        if (!file.is_open())
            return E_FAIL;

        auto pJson = make_shared<json>();
        file >> *pJson;

        {
            unique_lock<shared_mutex> lock(m_CacheMutex);
            m_JsonCache[strFilePath] = pJson;
        }
        outJson = *pJson;
    }
    catch (const std::exception& ex) // 얻다 던짐?
    {
        Engine::CGameInstance::GetInstance()->Add_DebugMessage(ex.what());
        file.close();
        //Console.WriteLine(L"Json load error: " + Engine::To_WString(ex.what()));
        return E_FAIL;
    }

    file.close();
    return S_OK;
}

//----------------------------------------

HRESULT CJson_Manager::Save_Bool(const bool& data, const std::string& variableName, nlohmann::json& jsonContainer)
{
    try
    {
        jsonContainer[variableName] = data;
    }
    catch (...)
    {
        return E_FAIL;
    }

    return S_OK;
}

HRESULT CJson_Manager::Save_uInt(const unsigned int& data, const std::string& variableName, nlohmann::json& jsonContainer)
{
    try
    {
        jsonContainer[variableName] = data;
    }
    catch (...)
    {
        // 뿌직
        return E_FAIL;
    }
    return S_OK;
}

HRESULT CJson_Manager::Save_Int(const int& data, const std::string& variableName, nlohmann::json& jsonContainer)
{
    try
    {
        jsonContainer[variableName] = data;
    }
    catch (...)
    {
        return E_FAIL;
    }

    return S_OK;
}

HRESULT CJson_Manager::Save_Float(const float& data, const std::string& variableName, nlohmann::json& jsonContainer)
{
    try
    {
        jsonContainer[variableName] = data;
    }
    catch (...)
    {
        return E_FAIL;
    }

    return S_OK;
}

HRESULT CJson_Manager::Save_Float2(const DirectX::XMFLOAT2& data, const string& variableName, nlohmann::json& jsonContainer)
{
    try
    {
        nlohmann::json vector;

        vector["x"] = data.x;
        vector["y"] = data.y;

        jsonContainer[variableName] = vector;
    }
    catch (...)
    {
        return E_FAIL;
    }
    return S_OK;
}
HRESULT CJson_Manager::Save_Float3(const DirectX::XMFLOAT3& data, const std::string& variableName, nlohmann::json& jsonContainer)
{
    try
    {
        nlohmann::json vector;

        vector["x"] = data.x;
        vector["y"] = data.y;
        vector["z"] = data.z;

        jsonContainer[variableName] = vector;
    }
    catch (...)
    {
        return E_FAIL;
    }
    return S_OK;
}
HRESULT CJson_Manager::Save_Float4(const DirectX::XMFLOAT4& data, const std::string & variableName, nlohmann::json& jsonContainer)
{
    try
    {
        nlohmann::json vector;

        vector["x"] = data.x;
        vector["y"] = data.y;
        vector["z"] = data.z;
        vector["w"] = data.w;

        jsonContainer[variableName] = vector;
    }
    catch (...)
    {
        return E_FAIL;
    }
    return S_OK;
}

HRESULT CJson_Manager::Save_Matrix(const DirectX::XMFLOAT4X4& data, const std::string& variableName, nlohmann::json& jsonContainer)
{
    try
    {
        nlohmann::json matrix;

        matrix["11"] = data._11;
        matrix["12"] = data._12;
        matrix["13"] = data._13;
        matrix["14"] = data._14;
        matrix["21"] = data._21;
        matrix["22"] = data._22;
        matrix["23"] = data._23;
        matrix["24"] = data._24;
        matrix["31"] = data._31;
        matrix["32"] = data._32;
        matrix["33"] = data._33;
        matrix["34"] = data._34;
        matrix["41"] = data._41;
        matrix["42"] = data._42;
        matrix["43"] = data._43;
        matrix["44"] = data._44;

        jsonContainer[variableName] = matrix;
    }
    catch (...)
    {
        return E_FAIL;
    }
    return S_OK;
}

HRESULT CJson_Manager::Load_Bool(bool& data, const std::string& variableName, const nlohmann::json& jsonContainer)
{
    try
    {
        auto iterator = jsonContainer.find(variableName);
        if (iterator == jsonContainer.end())
            return E_FAIL;
        if (iterator->is_boolean())
        {
            data = *iterator;
        }
        else
        {
            return E_FAIL; // 잘못된 타입
        }
    }
    catch (...)
    {
        return E_FAIL;
    }

    return S_OK;
}

HRESULT CJson_Manager::Load_uInt(unsigned int& data, const std::string& variableName, const nlohmann::json& jsonContainer)
{
    try
    {
        auto iterator = jsonContainer.find(variableName);
        if (iterator == jsonContainer.end())
            return E_FAIL;
        if (iterator->is_boolean())
        {
            data = *iterator;
        }
        else
        {
            return E_FAIL; // 잘못된 타입
        }
    }
    catch (...)
    {
        return E_FAIL;
    }

    return S_OK;
}

HRESULT CJson_Manager::Load_Int(int& data, const std::string& variableName, const nlohmann::json& jsonContainer)
{
    try
    {
        auto iterator = jsonContainer.find(variableName);
        if (iterator == jsonContainer.end())
            return E_FAIL;
        if (iterator->is_boolean())
        {
            data = *iterator;
        }
        else
        {
            return E_FAIL; // 잘못된 타입
        }
    }
    catch (...)
    {
        return E_FAIL;
    }

    return S_OK;
}

HRESULT CJson_Manager::Load_Float(float& data, const std::string& variableName, const nlohmann::json& jsonContainer)
{
    try
    {
        auto iterator = jsonContainer.find(variableName);
        if (iterator == jsonContainer.end())
            return E_FAIL;
        if (iterator->is_number())
        {
            data = static_cast<float>(*iterator);
        }
        else
        {
            return E_FAIL; // 잘못된 타입
        }
    }
    catch (...)
    {
        return E_FAIL;
    }

    return S_OK;
}

HRESULT CJson_Manager::Load_Float2(DirectX::XMFLOAT2& data, const std::string& variableName, const nlohmann::json& jsonContainer)
{
    try
    {
        auto iterator = jsonContainer.find(variableName);
        if (iterator == jsonContainer.end())
            return E_FAIL;
        const nlohmann::json& JSONObject = *iterator;

        auto xIterator = JSONObject.find("x");
        if (xIterator == JSONObject.end())
            return E_FAIL;
        auto yIterator = JSONObject.find("y");
        if (yIterator == JSONObject.end())
            return E_FAIL;

        data.x = static_cast<Engine::_float>(*xIterator);
        data.y = static_cast<Engine::_float>(*yIterator);

    }
    catch (...)
    {
        return E_FAIL;
    }

    return S_OK;
}

HRESULT CJson_Manager::Load_Float3(DirectX::XMFLOAT3& data, const std::string& variableName, const nlohmann::json& jsonContainer)
{
    try
    {
        auto iterator = jsonContainer.find(variableName);
        if (iterator == jsonContainer.end())
            return E_FAIL;
        const nlohmann::json& JSONObject = *iterator;

        auto xIterator = JSONObject.find("x");
        if (xIterator == JSONObject.end())
            return E_FAIL;
        auto yIterator = JSONObject.find("y");
        if (yIterator == JSONObject.end())
            return E_FAIL;
        auto zIterator = JSONObject.find("z");
        if (zIterator == JSONObject.end())
            return E_FAIL;

        data.x = static_cast<Engine::_float>(*xIterator);
        data.y = static_cast<Engine::_float>(*yIterator);
        data.z = static_cast<Engine::_float>(*zIterator);

    }
    catch (...)
    {
        return E_FAIL;
    }

    return S_OK;
}

HRESULT CJson_Manager::Load_Float4(DirectX::XMFLOAT4& data, const std::string& variableName, const nlohmann::json& jsonContainer)
{
    try
    {
        auto iterator = jsonContainer.find(variableName);
        if (iterator == jsonContainer.end())
            return E_FAIL;
        const nlohmann::json& JSONObject = *iterator;

        auto xIterator = JSONObject.find("x");
        if (xIterator == JSONObject.end())
            return E_FAIL;
        auto yIterator = JSONObject.find("y");
        if (yIterator == JSONObject.end())
            return E_FAIL;
        auto zIterator = JSONObject.find("z");
        if (zIterator == JSONObject.end())
            return E_FAIL;
        auto wIterator = JSONObject.find("w");
        if (wIterator == JSONObject.end())
            return E_FAIL;

        data.x = static_cast<Engine::_float>(*xIterator);
        data.y = static_cast<Engine::_float>(*yIterator);
        data.z = static_cast<Engine::_float>(*zIterator);
        data.w = static_cast<Engine::_float>(*wIterator);

    }
    catch (...)
    {
        return E_FAIL;
    }

    return S_OK;
}

HRESULT CJson_Manager::Load_Matrix(DirectX::XMFLOAT4X4& data, const std::string& variableName, const nlohmann::json& jsonContainer)
{
    try
    {
        auto variableIterator = jsonContainer.find(variableName);
        if (variableIterator == jsonContainer.end())
            return E_FAIL;

        const nlohmann::json& JSONObject = *variableIterator;

        auto iterator = JSONObject.find("11");
        if (iterator != JSONObject.end())
            data._11 = static_cast<_float>(*iterator);
        iterator = JSONObject.find("12");
        if (iterator != JSONObject.end())
            data._12 = static_cast<_float>(*iterator);
        iterator = JSONObject.find("13");
        if (iterator != JSONObject.end())
            data._13 = static_cast<_float>(*iterator);
        iterator = JSONObject.find("14");
        if (iterator != JSONObject.end())
            data._14 = static_cast<_float>(*iterator);
        iterator = JSONObject.find("21");
        if (iterator != JSONObject.end())
            data._21 = static_cast<_float>(*iterator);
        iterator = JSONObject.find("22");
        if (iterator != JSONObject.end())
            data._22 = static_cast<_float>(*iterator);
        iterator = JSONObject.find("23");
        if (iterator != JSONObject.end())
            data._23 = static_cast<_float>(*iterator);
        iterator = JSONObject.find("24");
        if (iterator != JSONObject.end())
            data._24 = static_cast<_float>(*iterator);
        iterator = JSONObject.find("31");
        if (iterator != JSONObject.end())
            data._31 = static_cast<_float>(*iterator);
        iterator = JSONObject.find("32");
        if (iterator != JSONObject.end())
            data._32 = static_cast<_float>(*iterator);
        iterator = JSONObject.find("33");
        if (iterator != JSONObject.end())
            data._33 = static_cast<_float>(*iterator);
        iterator = JSONObject.find("34");
        if (iterator != JSONObject.end())
            data._34 = static_cast<_float>(*iterator);
        iterator = JSONObject.find("41");
        if (iterator != JSONObject.end())
            data._41 = static_cast<_float>(*iterator);
        iterator = JSONObject.find("42");
        if (iterator != JSONObject.end())
            data._42 = static_cast<_float>(*iterator);
        iterator = JSONObject.find("43");
        if (iterator != JSONObject.end())
            data._43 = static_cast<_float>(*iterator);
        iterator = JSONObject.find("44");
        if (iterator != JSONObject.end())
            data._44 = static_cast<_float>(*iterator);

    }
    catch (...)
    {
        return E_FAIL;
    }

    return S_OK;
}

HRESULT CJson_Manager::Save_String(const std::string& data, const std::string& variableName, nlohmann::json& jsonContainer)
{
    try
    {
        jsonContainer[variableName] = data;
    }
    catch (...)
    {
        return E_FAIL;
    }
    return S_OK;
}

HRESULT CJson_Manager::Load_String(std::string& data, const std::string& variableName, const nlohmann::json& JSONObject)
{
    try
    {
        auto JSONIterator = JSONObject.find(variableName);
        if (JSONIterator == JSONObject.end())
            return E_FAIL;
        if (JSONIterator->is_string())
        {
            const std::string& source = JSONObject[variableName];
            data.resize(source.size());

            std::memcpy(&data[0], source.data(), source.size());
        }
    }
    catch (...)
    {
        data.clear();
        return E_FAIL;
    }

    return S_OK;
}

HRESULT CJson_Manager::Save_WString(const std::wstring& data, const std::string& variableName, nlohmann::json& jsonContainer)
{
    try
    {
        jsonContainer[variableName] = Engine::To_String(data);
    }
    catch (...)
    {
        return E_FAIL;
    }
    return S_OK;
}

HRESULT CJson_Manager::Load_WString(std::wstring& data, const std::string& variableName, const nlohmann::json& JSONObject)
{
    try
    {
        auto iterator = JSONObject.find(variableName);
        if(iterator == JSONObject.end())
            return E_FAIL;
        if (iterator->is_string())
        {
            const std::string& source = *iterator;
            data = Engine::To_WString(source);
        }
    }
    catch (...)
    {
        data.clear();
        return E_FAIL;
    }

    return S_OK;
}


void CJson_Manager::InvalidateCache(const _wstring& strFilePath)
{
    unique_lock<shared_mutex> lock(m_CacheMutex);
    m_JsonCache.erase(strFilePath);
}

void CJson_Manager::Clear_AllCache()
{
    unique_lock<shared_mutex> lock(m_CacheMutex);
    m_JsonCache.clear();
}

unsigned int CJson_Manager::Release()
{
    unique_lock<shared_mutex> lock(m_CacheMutex);
    m_JsonCache.clear();

    return 0;
}

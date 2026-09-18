#pragma once
#include "Engine_Defines.h"
#include "Client_Enum.h"

namespace Client
{
#pragma region NPC Script

    struct NPCScriptLine
    {
        string speakerName = {}; // 대상 이름
        string text = {};    // 실제 나올 대화
        _float delay = {}; // 자동 넘김 시간 (0이면 수동)
        _int mouth = {};
        _int emotion = {};
    };

    struct NPCScript
    {
        string scriptID;    // 스크립트 키 값
        vector<NPCScriptLine> lines;    // 대화가 여러개 일 수 있으니
        string NPCName;
    };
#pragma endregion

#pragma region QuestTextBallon

    struct QuestTextBallonScriptLine
    {
        string speakerName = {}; // 대상 이름
        string text = {};        // 실제 나올 대화
        _float delay = {};       // 자동 넘김 시간 (0이면 수동)
    };

    struct QuestTextBallonScript
    {
        string scriptID;    // 스크립트 키 값
        vector<QuestTextBallonScriptLine> lines;    // 대화가 여러개 일 수 있으니
    };

#pragma endregion

#pragma region Quest Data

    struct QUEST_REWARD
    {
        _int iGold = 0;
        _int iExp = 0;
        vector<_int> iItemTypes;
        vector<_int> iItemCounts;
    };

    struct QUEST_OBJECTIVE
    {
        // 퀘스트 타입
        _wstring strQuestType = {};

        // npc
        _wstring strTargetNpcName = {};
        _wstring strNpcName = {};

        // 몬스터 처치
        _wstring strMonsterName = {};
        _int iTargetKillCount = 0;     // 목표 처치 수
        _int iCurrentKillCount = 0;    // 현재 처치 수

        // item
        _wstring strTargetItemTag = {};
    };

#pragma endregion


#pragma region Skill Script

    struct SkillScriptLine
    {
        string SkillName;   // 스킬 이름
        string text;        // 실제 나올 대화
    };

    struct SkillScript
    {
        string scriptID;    // 스크립트 키 값
        vector<SkillScriptLine> lines;    // 대화가 여러개 일 수 있으니
    };

#pragma endregion

#pragma region ITEM_INFO

    // enum에 대한 위험성 주의
    struct Item_Info
    {
        _int    Type = 0;               // Enum타입으로 받을 아이템 타입 (엔진에 있는 ITEM_TYPE으로 캐스팅 해서 쓰세요.)
        string  Name = {"Non"};         // 텍스트로 출력될 아이템 이름
        _int    Grade = 0;              // Enum타입으로 받을 아이템 등급

        // 아이템이 가질 수치들 (ItemIcon 클래스가 가지는 스트링과 조합하여 해당 클래스에서 텍스트를 랜더해야함)
        _int    iMaxHp = 0;             // 장비의 추가체력
        _int    iMaxMp = 0;             // 장비의 추가 MP
        _int    iPower = 0;             // 장비의 추가 공격력
        _int    iHandicraft = 0;        // 장비의 추가 손재주
        _int    iIntellect = 0;         // 장비의 추가 지능
        _int    iWill = 0;              // 장비의 추가 의지력
        _int    iLuck = 0;              // 장비의 추가 행운
        _int    iAtk, iAmor = 0;        // 장비의 추가 공격력, 방어력

        _float  Weight = 0.f;           // 아이템의 무게
        _float  Value = 0.f;            // 아이템의 가치
        _int    MaxCount = 0;           // 중복 아이템을 소지시 가질 수 있는 최대 개수

        string  Coment = {};                 // 아이템에 대한 코멘트(ex. "고블린의 기술력은 세계 제이이이일~~~~!")
        string  Coment2 = {};                // 소비 아이템에 대한 코멘트(ex. "포션은 체력이 찹니다.")
        string  ImgObjectProtoTag = {};      // 이미지 파츠가 사용할 오브젝트 프로토 태그
        string  TextureProtoTag = {};        // 아이템 텍스처를 나타낼 파츠가 프로토타입 태그

        _float  Durability = 0.f;      // 아이템의 내구도

        _int    iEquipmentIdx = -1;

    };

    struct ITEM_META
    {
        _int ItemKey = {};           // 아이템 키 값(문자열을 대신할 고유 벨류)
        Item_Info Infos = {};        // 아이템 정보들
    };

#pragma endregion


#pragma region 3D_Info Scr

    struct tag3D_Info_Line
    {
        string text;
    };

    struct tag3D_Info_Scr
    {
        string scriptID;    // 스크립트 키 값
        vector<tag3D_Info_Line> lines;    // 대화가 여러개 일 수 있으니
    };

#pragma endregion


#pragma region Effect
    struct EffectData
    {
        std::string effectNameA{""};
        std::wstring effectName{L""};
        _uint effectCount{ 0 };
        _int additionalEffectCount{ 0 };
    };

    struct SpriteUV
    {
        // 어떤 방식인지 구분
        bool m_bUseSpriteSheet = false;    // true면 sprite sheet 방식, false면 낱장 방식

        // Sprite Sheet용 정보
        int   m_iSpriteFrameX = 0;         // 현재 X 인덱스
        int   m_iSpriteFrameY = 0;         // 현재 Y 인덱스
        int   m_iSpriteMaxX = 1;           // 총 열 수 (ex: 4)
        int   m_iSpriteMaxY = 1;           // 총 행 수 (ex: 4)

        float m_fSpriteInterval = 0.1f;    // 한 프레임당 지속 시간
        float m_fSpriteTimer = 0.f;        // 프레임 시간 누적용

        _float2 m_vSpriteUVOffset = { 0.f, 0.f };  // 셰이더에 전달할 UV 오프셋
        _float2 m_vSpriteUVScale = { 1.f, 1.f };  // 셰이더에 전달할 UV 스케일

        // 낱장 텍스처 선택용 인덱스 (SRV 배열 기반)
        int   m_iActiveSRVIndex = 0;       // 현재 선택된 텍스처 인덱스
        int   m_iNumSRVs = 1;              // 총 낱장 텍스처 개수 (CTexture에서 Get_NumSRVs로 받아옴)
        int m_iMaxValidFrameCount = -1;
    };
#pragma endregion


#pragma region DamageParams
    // 데미지 계산용
    struct DamageParams
    {
        _float fBaseDamage = 0.f;   // 직접 지정하거나, 0이면 상태 기반 계산
        _float fAtkRatio = 1.f;     // 기본공격비율
        _int   iFixedDamage = 0;    // 고정 피해 추가
        _bool  bCanCrit = true;     // 크리티컬이 필요할 때 만 사용
        string strSkillName;        // 스킬 이름
        _int   iBrakePower;         // 브레이크 파워
    };
#pragma endregion
}

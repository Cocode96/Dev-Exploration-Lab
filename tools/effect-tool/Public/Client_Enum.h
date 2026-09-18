#pragma once
#include "Engine_Defines.h"

namespace Client
{
    enum EQuestState { NOTSTARTED, INPROGRESS, COMPLETED, REWARD };

    enum EItem
    {
        Invalid = -1, WOOD, EGG, MILK
    };

    enum Interaction
    {
        // 미리 만들었던 상호작용들은 지원이가 만들어둔 지원 애니메이션의 인덱스가 꼬이기 때문에 중간에 넣을 수 없음. - 성현
        // 흑흑 죄송합니다 인터렉션 enum값에 따라 애니메이션 분류해서 실행하고 있습니다요. 애니메이션 적용된 녀석들은 윗줄로 뺐습니다
        // 빠른 시일 내로 순서 상관없도록 변경하겠습니다 - 지원
        INTER_EGG, INTER_MILK, INTER_TELL, INTER_MOONGATE

        ,INTER_CRAFT, INTER_ATTACK, INTER_STOP/*, INTER_TELL*/, INTER_RIDE, INTER_PLAY, INTER_CAMPFIRE
        , INTER_HAND, /*INTER_EGG, INTER_MILK,*/ INTER_HURB, INTER_SHEEP, INTER_TREE
        , INTER_ENTER_BUILDING, /*INTER_MOONGATE*/ INTER_ENTER_DUNGEON, INTER_GODNESS
        , INTER_MONSTER
        , INTER_DYE_PANT, INTER_DYE_JACKET, INTER_DYE_HAT, INTER_DYE_GLOVES, INTER_DYE_SHOES
        , INTER_DUNGEON_CRYSTAL, INTER_BONFIRE
        , INTER_END
    };

    pair<int, int> Get_InteractionUV(Interaction _interaction);

    enum ENpc
    {
        NPC_DUNCAN, NPC_RANALD, NPC_ENDELYON, NPC_ALISSA, NPC_DEIAN, NPC_MERCHANTCAT, NPC_NAO, NPC_STRANGECAT, NPC_FERGHUS, NPC_TARLACH, NPC_MAX, NPC_END
    };

    enum EMonster
    {
        MONSTER_ANIMAL, MONSTER_MORRIGHAN, MONSTER_END
    };

    enum EAnimalMonster
    {
        MONSTER_ANIMAL_WOLF,
        MONSTER_ANIMAL_FOX,
        MONSTER_ANIMAL_BEAR,
        MONSTER_ANIMAL_RABBIT,
        MONSTER_ANIMAL_END
    };

    enum EClass
    {
        CLASS_EXPERTBARD,
        CLASS_SWORDMASTER,
        CLASS_ICEMAGE,
        CLASS_END
    };

    enum Damage_Color_Type
    {
        Default,            // 일반 공격 (기본 상태)
        Gradation_Red,      // 특수 공격
        Red,                // 플레이어가 피격당함
        Damage_Color_Type_END
    };

    enum Damage_Text_Type
    {
        Critical,               // 치명타
        MultiHit,               // 멀티 히트(둘 이상 공격 시 발동)
        Counter,                // 카운터(스킬 준비 중인 상대를 공격 시 발동)
        Vulnerable,             // 무방비(브레이트 된 상대를 공격 시 발동)
        FirstAttack,            // 퍼스트 어택(풀피인 상대를 공격 시 발동)
        Break,                  // 브레이크(상대의 브레이크 게이지를 모두 채웠을 시 발동)
        Finish,                 // 피니쉬(상대를 행동 불능으로 만들었을 때 발동)
        Damage_Text_Type_END
    };

    enum ECombatState
    {
        COMBAT_PEACE,
        COMBAT_ATTACK,
        COMBAT_SKILL_READY,
        COMBAT_HIT,
        COMBAT_UNABLECOMBAT,
        COMBAT_BRAKE,
        COMBAT_END
    };

    // 소속이 상점인지 인벤토리인지
    enum AFFILIATION_TYPE
    {
        STORE,
        INVENTORY,
        AFFILIATION_TYPE_END
    };

    enum GIMIC_STATE { IDLE, START, RUNNING, DONE };

    // 유아이 전용
    enum Skill_Type
    {
        MelodyShock,
        TripleStroke,
        BardsTail,
        BattleSymphony,

        GlacierCutter,
        FreezingField,
        FrozenOrb,
        AbsoluteZero,
        Skill_Type_End
    };

    enum EInventoryFilterGroup
    {
        All,            // 전체
        Misc,           // 코인·재료·기타
        Consumable,     // 음식·포션·붕대·피닉스깃털·퀘스트
        Equipment,       // 장비·탈것·펫
        EInventoryFilterGroup_END
    };

}

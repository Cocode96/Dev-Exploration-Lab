#pragma once

//#define NOMINMAX
#include <Windows.h>
#include <process.h>
#include "Client_Util.h"
#include "Client_Struct.h"
#include "Client_Enum.h"

#pragma region ComPtr
#include <d3d11.h>
#include <wrl/client.h>
using Microsoft::WRL::ComPtr;
#pragma endregion

#define FLOAT_EPSILON 1e-5f

namespace Client
{
#ifdef EFFECT_TOOL
    const unsigned int g_iWinSizeX = 1600;
    const unsigned int g_iWinSizeY = 900;
#else
	const unsigned int		g_iWinSizeX = 1920;
	const unsigned int		g_iWinSizeY = 1080;
#endif

	enum LEVEL { LEVEL_STATIC, LEVEL_LOADING, LEVEL_LOGO, LEVEL_GAMEPLAY, LEVEL_MAPTOOL,
                LEVEL_STATEEDIT, LEVEL_EFFECT_TOOL, LEVEL_UI_TOOL, LEVEL_DUNGEON, LEVEL_GLASGAVELEN,
                LEVEL_ALTER, LEVEL_TESTMAP, LEVEL_SIDHESNEACHTA, LEVEL_NAOZONEBLACK, LEVEL_DYE,
                LEVEL_END };

    static const wstring g_strModelPrototypeTag = { TEXT("Prototype_Component_Model_") };
}

extern		HINSTANCE	g_hInstance;
extern		HWND		g_hWnd;

extern      bool       g_IsFullScreen;

using namespace Client;


// Shader_VtxPosTex_UvDivision.hlsl
#define VtxPosTex_Division_2D_Pass 0
#define VtxPosTex_Division_2D_Pass_Glow 1
#define VtxPosTex_Division_2D_Pass_Glow_For_Black 2
#define VtxPosTex_Division_2D_Change_Color_Pass 3
#define VtxPosTex_Transition_Black_Pass 4
#define VtxPosTex_Transition_White_Pass 5
#define VtxPosTex_Transition_DualPhase_Pass 6
#define VtxPosTex_Bar_Animated_Pass 7
#define VtxPosTex_Bar_Static_Pass 8
#define VtxPosTex_Division_2D_Pass_Glow_HueSaturation_Special_Pass 9
#define VtxPosTex_Division_2D_Pass_Glow_HueSaturation_Pass 10

#define DYEUI_Pass 18
#define CustomDYEUI_Pass 20

#define NPCGREEN { 0.8471f, 1.0f, 0.0f, 1.0f }
#define MONSTERRED { 1.0f, 0.35f, 0.35f, 1.0f }


#define FONT_COLOR_WHITE        { 1.0f, 1.0f, 1.0f}
#define FONT_COLOR_BLACK        { 0.f, 0.f, 0.f}

#define GRADE_BASIC_COLOR3      { 1.0f,       1.0f,       1.0f}  // 255,255,255
#define GRADE_BEGINER_COLOR3    { 0.0f,       162.0f/255.0f, 74.0f/255.0f}
#define GRADE_EXPERT_COLOR3     { 32.0f/255.0f,120.0f/255.0f, 245.0f/255.0f}
#define GRADE_EPIC_COLOR3       { 231.0f/255.0f,22.0f/255.0f, 163.0f/255.0f}
#define GRADE_LEGEND_COLOR3     { 239.0f/255.0f,97.0f/255.0f,  24.0f/255.0f}

#define GRADE_BASIC_COLOR      { 1.0f,       1.0f,       1.0f,       1.0f }  // 255,255,255
#define GRADE_BEGINER_COLOR    { 0.0f,       162.0f/255.0f, 74.0f/255.0f, 1.0f }
#define GRADE_EXPERT_COLOR     { 32.0f/255.0f,120.0f/255.0f, 245.0f/255.0f,1.0f }
#define GRADE_EPIC_COLOR       { 231.0f/255.0f,22.0f/255.0f, 163.0f/255.0f,1.0f }
#define GRADE_LEGEND_COLOR     { 239.0f/255.0f,97.0f/255.0f,  24.0f/255.0f,1.0f }

#define MAX_TEXT_PARTS 7

#define Milk_Key 1
#define Egg_Key 2
#define Potion_Key 3
#define Bandage_Key 4
#define PhoenixFeather_Key 5
#define MorrighanFeather 11

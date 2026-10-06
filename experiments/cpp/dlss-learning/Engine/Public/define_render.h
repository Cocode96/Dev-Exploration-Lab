#pragma once

namespace RenderConfig
{
inline constexpr unsigned int input_width = 640;
inline constexpr unsigned int input_height = 360;
inline constexpr unsigned int output_width = 1280;
inline constexpr unsigned int output_height = 720;
inline constexpr unsigned int window_width = 1280;
inline constexpr unsigned int window_height = 720;
inline constexpr wchar_t window_class_name[] = L"DlssApplicationWindow";
#ifdef DLSS_MUSEUM
inline constexpr char version[] = "0.4.0-museum";
#else
inline constexpr char version[] = "0.3.0-source";
#endif
}

#include "MainApp.h"
#include "Experiment.h"
#include "define_version.h"
#include <cmath>
#include <iomanip>
#include <sstream>
#include <string>

namespace UpdateOrder
{
void MainApp::reset()
{
    m_simulation = Simulation(m_orders.at(m_order_index), m_motion);
    m_paused = false;
    m_deadline = std::chrono::steady_clock::now() + std::chrono::duration_cast<std::chrono::steady_clock::duration>(std::chrono::duration<double>(4.0 / m_fps));
    InvalidateRect(m_window, nullptr, FALSE);
}

void MainApp::select(const std::string& name)
{
    for (size_t index = 0; index < m_orders.size(); ++index)
        if (Simulation::name(m_orders[index]) == name) { m_order_index = index; reset(); return; }
}

void MainApp::advance_frame()
{
    if (m_simulation.frame() >= m_fps) return;
    m_simulation.advance(1.0 / m_fps);
    if (m_simulation.frame() == m_fps) m_paused = true;
    InvalidateRect(m_window, nullptr, FALSE);
}

void MainApp::key(WPARAM key_code)
{
    switch (key_code)
    {
    case '1': select("PAWC"); break;
    case '2': select("PWAC"); break;
    case '3': select("CPAW"); break;
    case '4': select("AWCP"); break;
    case '5': select("WCPA"); break;
    case 'F': m_fps = m_fps == 30 ? 60 : m_fps == 60 ? 144 : 30; reset(); break;
    case 'M': m_motion = m_motion == Simulation::Motion::steady ? Simulation::Motion::reverse : Simulation::Motion::steady; reset(); break;
    case 'R': reset(); break;
    case VK_UP: m_order_index = (m_order_index + m_orders.size() - 1) % m_orders.size(); reset(); break;
    case VK_DOWN: m_order_index = (m_order_index + 1) % m_orders.size(); reset(); break;
    case VK_SPACE:
        if (m_simulation.frame() < m_fps)
        {
            m_paused = !m_paused;
            m_deadline = std::chrono::steady_clock::now() + std::chrono::duration_cast<std::chrono::steady_clock::duration>(std::chrono::duration<double>(4.0 / m_fps));
        }
        break;
    case VK_RIGHT: advance_frame(); m_paused = true; break;
    case VK_END: while (m_simulation.frame() < m_fps) advance_frame(); break;
    case VK_ESCAPE: DestroyWindow(m_window); break;
    }
    InvalidateRect(m_window, nullptr, FALSE);
}

void MainApp::paint(HDC dc, const RECT& area)
{
    const auto fill = [dc](RECT rect, COLORREF color)
    {
        HBRUSH brush = CreateSolidBrush(color); FillRect(dc, &rect, brush); DeleteObject(brush);
    };
    fill(area, RGB(18, 23, 33));
    SetBkMode(dc, TRANSPARENT);
    HFONT font = CreateFontW(-18, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE, DEFAULT_CHARSET,
        OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY, DEFAULT_PITCH, L"Segoe UI");
    const auto old_font = SelectObject(dc, font);
    const auto text = [dc](int x, int y, const std::wstring& value, COLORREF color = RGB(220, 228, 240))
    {
        SetTextColor(dc, color); TextOutW(dc, x, y, value.c_str(), static_cast<int>(value.size()));
    };
    const auto number = [](double value)
    {
        std::wostringstream stream;
        stream << std::fixed << std::setprecision(3) << (std::abs(value) < 0.0005 ? 0.0 : value);
        return stream.str();
    };
    const auto line = [dc](int x1, int y1, int x2, int y2, COLORREF color, int width = 1)
    {
        HPEN pen = CreatePen(PS_SOLID, width, color); const auto old = SelectObject(dc, pen);
        MoveToEx(dc, x1, y1, nullptr); LineTo(dc, x2, y2); SelectObject(dc, old); DeleteObject(pen);
    };
    text(28, 20, L"GAME LOOP / UPDATE ORDER LAB    v" UPDATE_ORDER_VERSION_WIDE, RGB(118, 213, 231));
    text(28, 53, L"1  Correct     2  Stale pose     3  Stale camera     4  Hidden lag     5  Stale player + pose");
    text(28, 81, L"Up/Down  All 24 orders     F  FPS     M  Motion     R  Replay     Space  Pause     Right  Step     End  Finish");
    const auto name = Simulation::name(m_orders[m_order_index]);
    std::wstring order;
    for (const char stage : name) { if (!order.empty()) order += L" -> "; order += static_cast<wchar_t>(stage); }
    text(28, 120, order + L"   |   " + std::to_wstring(m_fps) + L" FPS   |   " +
        (m_motion == Simulation::Motion::steady ? L"steady" : L"reverse at 0.5 s") + L"   |   frame " + std::to_wstring(m_simulation.frame()) +
        L"   |   " + (m_paused ? L"PAUSED" : L"PLAYING"), RGB(255, 200, 124));
    text(28, 150, L"P Player world transform    A Local animation pose    W Weapon attachment    C Camera follow");
    const auto& state = m_simulation.current();
    const auto reference = m_simulation.reference();
    const auto error = m_simulation.errors();
    constexpr COLORREF player_color = RGB(126, 181, 255), weapon_color = RGB(255, 187, 105), camera_color = RGB(107, 223, 174);
    for (int panel = 0; panel < 2; ++panel)
    {
        const int left = panel == 0 ? 24 : 560;
        fill({left, 192, left + 516, 495}, RGB(29, 37, 50));
        text(left + 18, 207, panel == 0 ? L"WORLD SPACE" : L"SCREEN SPACE  (world - camera)", RGB(118, 213, 231));
        text(left + 18, 236, L"White outlines: current-frame reference");
        const auto map = [panel, left](Simulation::Vec2 position) -> POINT
        {
            return {left + (panel == 0 ? 105 : 255) + static_cast<LONG>(std::lround(position.x * 1.5)),
                354 - static_cast<LONG>(std::lround(position.y * 1.5))};
        };
        for (int y = 285; y <= 435; y += 30) line(left + 20, y, left + 495, y, RGB(43, 53, 69));
        const auto draw = [&](const Simulation::State& pose, bool ghost)
        {
            const auto offset = panel == 0 ? Simulation::Vec2{} : pose.camera;
            const auto p = map(pose.player - offset), w = map(pose.weapon - offset), c = map(pose.camera - offset);
            line(p.x, p.y, w.x, w.y, ghost ? RGB(154, 165, 182) : weapon_color, ghost ? 1 : 2);
            const auto dot = [dc, ghost](POINT point, int radius, COLORREF color)
            {
                HPEN pen = CreatePen(PS_SOLID, 2, ghost ? RGB(240, 242, 247) : color);
                HBRUSH brush = CreateSolidBrush(color);
                const auto old_pen = SelectObject(dc, pen);
                const auto old_brush = SelectObject(dc, ghost ? GetStockObject(HOLLOW_BRUSH) : brush);
                Ellipse(dc, point.x - radius, point.y - radius, point.x + radius, point.y + radius);
                SelectObject(dc, old_pen); SelectObject(dc, old_brush); DeleteObject(pen); DeleteObject(brush);
            };
            dot(p, ghost ? 11 : 7, player_color);
            dot(w, ghost ? 10 : 6, weapon_color);
            line(c.x - 8, c.y, c.x + 8, c.y, ghost ? RGB(240, 242, 247) : camera_color, 2);
            line(c.x, c.y - 8, c.x, c.y + 8, ghost ? RGB(240, 242, 247) : camera_color, 2);
        };
        draw(reference, true); draw(state, false);
        text(left + 18, 458, L"Blue: player    Orange: weapon    Green: camera", RGB(170, 185, 205));
    }
    fill({24, 513, 1076, 694}, RGB(29, 37, 50));
    text(42, 528, L"Position error (world units)    Weapon world: " + number(error.weapon_world) + L"    Camera world: " + number(error.camera_world));
    text(42, 557, L"Weapon screen: " + number(error.weapon_screen) + L"    Player screen: " + number(error.player_screen));
    text(42, 592, L"Source age    W reads P: " + std::to_wstring(m_simulation.frame() - state.weapon_player_frame) + L" frame / " +
        number((m_simulation.elapsed() - state.weapon_player_time) * 1000.0) + L" ms");
    text(42, 622, L"W reads A: " + std::to_wstring(m_simulation.frame() - state.weapon_animation_frame) + L" frame / " +
        number((m_simulation.elapsed() - state.weapon_animation_time) * 1000.0) + L" ms     C reads P: " +
        std::to_wstring(m_simulation.frame() - state.camera_player_frame) + L" frame / " +
        number((m_simulation.elapsed() - state.camera_player_time) * 1000.0) + L" ms");
    text(42, 658, Simulation::respects_dependencies(m_orders[m_order_index]) ? L"Dependencies satisfied: P before W/C, A before W." :
        L"Dependency violation: at least one consumer reads a previous-frame value.", RGB(255, 200, 124));
    text(28, 717, L"Playback 0.25x. Simulation dt is unchanged. Input-to-display latency and actual FPS are not measured.", RGB(153, 170, 191));
    text(28, 746, L"A local pose is independent of P here. No root motion, camera damping, physics or interpolation.", RGB(153, 170, 191));
    SelectObject(dc, old_font); DeleteObject(font);
}

LRESULT CALLBACK MainApp::window_proc(HWND window, UINT message, WPARAM w_param, LPARAM l_param)
{
    if (message == WM_NCCREATE)
    {
        const auto* creation = reinterpret_cast<CREATESTRUCTW*>(l_param);
        SetWindowLongPtrW(window, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(creation->lpCreateParams));
    }
    auto* app = reinterpret_cast<MainApp*>(GetWindowLongPtrW(window, GWLP_USERDATA));
    if (!app) return DefWindowProcW(window, message, w_param, l_param);
    switch (message)
    {
    case WM_KEYDOWN: app->key(w_param); return 0;
    case WM_ERASEBKGND: return 1;
    case WM_PAINT:
    {
        PAINTSTRUCT paint{}; HDC dc = BeginPaint(window, &paint);
        RECT area{}; GetClientRect(window, &area);
        HDC memory = CreateCompatibleDC(dc);
        HBITMAP bitmap = CreateCompatibleBitmap(dc, area.right, area.bottom);
        const auto old_bitmap = SelectObject(memory, bitmap);
        app->paint(memory, area);
        BitBlt(dc, 0, 0, area.right, area.bottom, memory, 0, 0, SRCCOPY);
        SelectObject(memory, old_bitmap); DeleteObject(bitmap); DeleteDC(memory); EndPaint(window, &paint);
        return 0;
    }
    case WM_DESTROY: PostQuitMessage(0); return 0;
    default: return DefWindowProcW(window, message, w_param, l_param);
    }
}

int MainApp::run()
{
    m_orders = Experiment::orders();
    SetProcessDPIAware();
    WNDCLASSW window_class{};
    window_class.lpfnWndProc = window_proc;
    window_class.hInstance = GetModuleHandleW(nullptr);
    window_class.hCursor = LoadCursorW(nullptr, IDC_ARROW);
    window_class.lpszClassName = L"UpdateOrderLab";
    if (!RegisterClassW(&window_class)) return 1;
    RECT area{0, 0, 1100, 790};
    const DWORD style = WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX;
    AdjustWindowRect(&area, style, FALSE);
    m_window = CreateWindowW(window_class.lpszClassName, L"Game Loop Update Order Lab", style, CW_USEDEFAULT, CW_USEDEFAULT,
        area.right - area.left, area.bottom - area.top, nullptr, nullptr, window_class.hInstance, this);
    if (!m_window) return 1;
    select("AWCP");
    ShowWindow(m_window, SW_SHOW);
    MSG message{};
    for (;;)
    {
        while (PeekMessageW(&message, nullptr, 0, 0, PM_REMOVE))
        {
            if (message.message == WM_QUIT) return 0;
            TranslateMessage(&message); DispatchMessageW(&message);
        }
        if (!m_paused && m_simulation.frame() < m_fps && std::chrono::steady_clock::now() >= m_deadline)
        {
            advance_frame();
            m_deadline += std::chrono::duration_cast<std::chrono::steady_clock::duration>(std::chrono::duration<double>(4.0 / m_fps));
        }
        else Sleep(1);
    }
}
}

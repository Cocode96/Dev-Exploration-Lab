#include "MainApp.h"
#include "Experiment.h"
#include "define_experiment.h"
#include "define_version.h"

#include <algorithm>
#include <cmath>
#include <iomanip>
#include <sstream>
#include <string>

namespace Timestep
{
void MainApp::reset()
{
    m_simulations = {Simulation(Simulation::Mode::variable), Simulation(Simulation::Mode::fixed), Simulation(Simulation::Mode::interpolated)};
    m_frames = Experiment::schedule(m_fps, m_stall);
    m_frame = 0;
    m_paused = false;
    m_deadline = std::chrono::steady_clock::now() + std::chrono::duration_cast<std::chrono::steady_clock::duration>(std::chrono::duration<double>(m_frames[0]));
    InvalidateRect(m_window, nullptr, FALSE);
}

void MainApp::advance_frame()
{
    if (m_frame >= m_frames.size()) return;
    for (auto& simulation : m_simulations) simulation.advance(m_frames[m_frame]);
    ++m_frame;
    if (m_frame == m_frames.size()) m_paused = true;
    InvalidateRect(m_window, nullptr, FALSE);
}

void MainApp::key(WPARAM key_code)
{
    if (key_code >= '1' && key_code <= '3')
    {
        m_fps = key_code == '1' ? 30 : key_code == '2' ? 60 : 144;
        reset();
    }
    else if (key_code == 'H') { m_stall = !m_stall; reset(); }
    else if (key_code == 'R') reset();
    else if (key_code == VK_SPACE)
    {
        m_paused = !m_paused;
        if (m_frame < m_frames.size())
            m_deadline = std::chrono::steady_clock::now() + std::chrono::duration_cast<std::chrono::steady_clock::duration>(std::chrono::duration<double>(m_frames[m_frame]));
    }
    else if (key_code == VK_RIGHT) { advance_frame(); m_paused = true; }
    else if (key_code == VK_END) { while (m_frame < m_frames.size()) advance_frame(); }
    else if (key_code == VK_ESCAPE) DestroyWindow(m_window);
    InvalidateRect(m_window, nullptr, FALSE);
}

void MainApp::paint(HDC dc, const RECT& area)
{
    const auto fill = [dc](RECT rect, COLORREF color)
    {
        HBRUSH brush = CreateSolidBrush(color);
        FillRect(dc, &rect, brush);
        DeleteObject(brush);
    };
    fill(area, RGB(18, 23, 33));
    SetBkMode(dc, TRANSPARENT);
    HFONT font = CreateFontW(-18, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE, DEFAULT_CHARSET, OUT_DEFAULT_PRECIS,
        CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY, DEFAULT_PITCH, L"Segoe UI");
    const auto old_font = SelectObject(dc, font);
    const auto text = [dc](int x, int y, const std::wstring& value, COLORREF color = RGB(220, 228, 240))
    {
        SetTextColor(dc, color);
        TextOutW(dc, x, y, value.c_str(), static_cast<int>(value.size()));
    };
    const auto number = [](double value)
    {
        std::wostringstream stream;
        stream << std::fixed << std::setprecision(3) << value;
        return stream.str();
    };
    text(28, 20, L"GAME LOOP / TIMESTEP LAB    v" TIMESTEP_VERSION_WIDE, RGB(118, 213, 231));
    text(28, 52, L"1  30 FPS     2  60 FPS     3  144 FPS     H  Toggle 100ms gap     R  Replay");
    text(28, 80, L"Space  Pause/resume     Right  Step frame     End  Finish     Esc  Close");
    text(28, 118, L"Scripted input: " + std::to_wstring(m_fps) + L" FPS | gap " + (m_stall ? L"ON" : L"OFF") +
        L" | t = " + number(m_simulations[0].elapsed()) + L" s | " + (m_paused ? L"PAUSED" : L"PLAYING"));
    text(28, 145, L"Same recorded dt as CSV. Playback timing depends on OS/display; this is not an FPS benchmark.", RGB(153, 170, 191));
    const std::array<std::wstring, 3> labels{L"VARIABLE dt", L"FIXED 120 Hz", L"FIXED 120 Hz + INTERPOLATION"};
    const std::array<COLORREF, 3> colors{RGB(255, 174, 99), RGB(133, 179, 255), RGB(106, 224, 181)};
    const int track_left = 58, track_right = area.right - 55;
    const auto screen_x = [track_left, track_right](double x)
    {
        return track_left + static_cast<int>(std::round(x / 750.0 * (track_right - track_left)));
    };
    for (size_t index = 0; index < m_simulations.size(); ++index)
    {
        const int top = 185 + static_cast<int>(index) * 155;
        fill({24, top, area.right - 24, top + 143}, RGB(29, 37, 50));
        const auto& simulation = m_simulations[index];
        const auto& state = simulation.current();
        const auto display = simulation.displayed();
        text(40, top + 9, labels[index], colors[index]);
        text(475, top + 9, L"ticks " + std::to_wstring(simulation.steps()) + L" | age " +
            number((simulation.elapsed() - display.free_x / speed) * 1000.0) + L" ms");
        fill({track_left, top + 56, track_right, top + 58}, RGB(68, 81, 98));
        fill({track_left, top + 91, track_right, top + 93}, RGB(68, 81, 98));
        const int reference = screen_x(speed * simulation.elapsed());
        fill({reference - 1, top + 44, reference + 2, top + 68}, RGB(235, 238, 243));
        fill({screen_x(wall_left) - 2, top + 77, screen_x(wall_right) + 2, top + 107}, RGB(228, 99, 120));
        HBRUSH brush = CreateSolidBrush(colors[index]);
        const auto old_brush = SelectObject(dc, brush);
        const auto old_pen = SelectObject(dc, GetStockObject(NULL_PEN));
        for (const auto [x, y] : {std::pair{display.free_x, top + 57}, std::pair{display.collision_x, top + 92}})
        {
            const int center = screen_x(x);
            Ellipse(dc, center - 5, y - 5, center + 5, y + 5);
        }
        SelectObject(dc, old_pen);
        SelectObject(dc, old_brush);
        DeleteObject(brush);
        text(40, top + 112, L"Free " + number(state.free_x) + L" | accel error " +
            number(state.accelerated_x - 0.5 * acceleration * simulation.elapsed() * simulation.elapsed()) +
            L" | wall: " + (state.hit ? L"HIT" : state.missed ? L"MISSED" : L"approaching"));
    }
    text(28, 663, L"Upper track: constant speed + white analytical reference. Lower: endpoint-only wall collision.", RGB(153, 170, 191));
    text(28, 691, L"Interpolation changes display only. Smaller steps reduce tunneling risk, but do not replace CCD.", RGB(153, 170, 191));
    SelectObject(dc, old_font);
    DeleteObject(font);
}

LRESULT CALLBACK MainApp::window_proc(HWND window, UINT message, WPARAM w_param, LPARAM l_param)
{
    if (message == WM_NCCREATE)
    {
        auto* creation = reinterpret_cast<CREATESTRUCTW*>(l_param);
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
        PAINTSTRUCT paint{};
        HDC dc = BeginPaint(window, &paint);
        RECT area{}; GetClientRect(window, &area);
        HDC memory = CreateCompatibleDC(dc);
        HBITMAP bitmap = CreateCompatibleBitmap(dc, area.right, area.bottom);
        const auto old_bitmap = SelectObject(memory, bitmap);
        app->paint(memory, area);
        BitBlt(dc, 0, 0, area.right, area.bottom, memory, 0, 0, SRCCOPY);
        SelectObject(memory, old_bitmap);
        DeleteObject(bitmap); DeleteDC(memory);
        EndPaint(window, &paint);
        return 0;
    }
    case WM_DESTROY: PostQuitMessage(0); return 0;
    default: return DefWindowProcW(window, message, w_param, l_param);
    }
}

int MainApp::run()
{
    SetProcessDPIAware();
    WNDCLASSW window_class{};
    window_class.lpfnWndProc = window_proc;
    window_class.hInstance = GetModuleHandleW(nullptr);
    window_class.hCursor = LoadCursorW(nullptr, IDC_ARROW);
    window_class.lpszClassName = L"TimestepLab";
    if (!RegisterClassW(&window_class)) return 1;
    RECT area{0, 0, 1100, 735};
    const DWORD style = WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX;
    AdjustWindowRect(&area, style, FALSE);
    m_window = CreateWindowW(window_class.lpszClassName, L"Game Loop Timestep Lab", style,
        CW_USEDEFAULT, CW_USEDEFAULT, area.right - area.left, area.bottom - area.top, nullptr, nullptr, window_class.hInstance, this);
    if (!m_window) return 1;
    reset();
    ShowWindow(m_window, SW_SHOW);
    MSG message{};
    for (;;)
    {
        while (PeekMessageW(&message, nullptr, 0, 0, PM_REMOVE))
        {
            if (message.message == WM_QUIT) return 0;
            TranslateMessage(&message); DispatchMessageW(&message);
        }
        if (!m_paused && m_frame < m_frames.size() && std::chrono::steady_clock::now() >= m_deadline)
        {
            advance_frame();
            if (m_frame < m_frames.size())
                m_deadline += std::chrono::duration_cast<std::chrono::steady_clock::duration>(std::chrono::duration<double>(m_frames[m_frame]));
        }
        else Sleep(1);
    }
}
}

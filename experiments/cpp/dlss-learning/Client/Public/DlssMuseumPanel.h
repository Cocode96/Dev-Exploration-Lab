#pragma once

#include "MuseumSimulation.h"

struct ImFont;

namespace Engine { class ApplicationContext; }

namespace Client
{
class DlssMuseumPanel final
{
public:
    DlssMuseumPanel() { reset(); }
    void initialize();
    bool render(Engine::ApplicationContext& context);
    bool set_verification_case(unsigned int index);
    bool in_exhibit() const { return m_screen == Screen::Exhibit; }
    bool exit_requested() const { return m_exit_requested; }

private:
    enum class Screen { Title, Guide, Exhibit };
    void render_title();
    void begin_exhibit();
    void return_to_title();
    void render_image(Engine::ApplicationContext& context, Engine::MuseumSimulation::View view, const char* title);
    void render_lesson();
    void reset();

    Engine::MuseumSimulation m_simulation;
    Engine::MuseumSimulation::Settings m_settings;
    int m_room{};
    int m_resolution{1};
    bool m_playing{};
    bool m_show_vectors{true};
    bool m_show_code{};
    bool m_lesson_changed{true};
    float m_zoom{1.0f};
    Screen m_screen{Screen::Title};
    bool m_exit_requested{};
    ImFont* m_title_font{}; // ImGui font atlas가 소유한다.
};
}

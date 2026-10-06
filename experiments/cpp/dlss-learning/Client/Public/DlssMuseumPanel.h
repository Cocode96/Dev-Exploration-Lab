#pragma once

#include "MuseumSimulation.h"

namespace Engine { class ApplicationContext; }

namespace Client
{
class DlssMuseumPanel final
{
public:
    DlssMuseumPanel() { reset(); }
    bool render(Engine::ApplicationContext& context);
    void set_verification_case(unsigned int index);

private:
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
};
}

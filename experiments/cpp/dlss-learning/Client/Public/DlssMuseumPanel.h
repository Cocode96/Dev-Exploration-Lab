#pragma once

#include "MuseumSimulation.h"
#include "ExerciseRunner.h"
#include "VillageScene.h"
#include "MuseumCourse.h"
#include <array>

struct ImFont;

namespace Engine { class ApplicationContext; }

namespace Client
{
class DlssMuseumPanel final
{
public:
    DlssMuseumPanel() { reset(); }
    void initialize(const std::filesystem::path& directory);
    bool render(Engine::ApplicationContext& context);
    bool set_verification_case(unsigned int index);
    bool in_exhibit() const { return m_screen == Screen::Exhibit; }
    bool exit_requested() const { return m_exit_requested; }
    bool verify_village(Engine::ApplicationContext& context);

private:
    enum class Screen { Title, Guide, Exhibit };
    void render_title();
    void begin_exhibit();
    void return_to_title();
    void render_image(Engine::ApplicationContext& context, Engine::MuseumSimulation::View view, const char* title);
    void render_lesson();
    void select_lesson(int index);
    void render_exercise(Engine::ApplicationContext& context);
    void render_exercise_results(Engine::ApplicationContext& context);
    void save_progress();
    void load_progress();
    void render_village(Engine::ApplicationContext& context);
    void render_motion_controls();
    void render_jitter_comparison(Engine::ApplicationContext& context);
    void render_concept_model();
    void reset();

    Engine::MuseumSimulation m_simulation;
    Engine::MuseumSimulation m_exercise_snapshot;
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
    ImFont* m_code_font{};
    std::filesystem::path m_directory;
    Engine::ExerciseRunner m_exercise;
    Village::VillageScene m_village;
    Village::VillageScene::Settings m_village_settings;
    int m_lesson{}, m_step{}, m_exercise_room{-1};
    std::array<unsigned int, 14> m_progress{};
    std::array<bool, 3> m_exercise_passed{};
    std::array<char, 16384> m_code{};
    bool m_hint{}, m_open_exercise{}, m_village_mode{}, m_village_attempted{}, m_large_village{};
    int m_focus_mode{}, m_village_view{}, m_shape_view{2};
    bool m_show_outline{};
    bool m_disoccluded{};
    float m_exposure{2}, m_cpu_ms{10}, m_gpu_ms{8}, m_fps{60};
    bool m_jitter_playing{true};
    unsigned int m_jitter_frames{};
    float m_jitter_clock{}, m_jitter_zoom{2};
    float m_jitter_center_x{.45f}, m_jitter_center_y{.6f};
    Village::VillageScene::JitterAnalysis m_jitter_analysis;
    std::string m_save_status;
    std::string m_executed_code;
    int m_executed_room{-1};
    bool m_select_exercise_report{};
    bool m_exercise_difference{};
};
}

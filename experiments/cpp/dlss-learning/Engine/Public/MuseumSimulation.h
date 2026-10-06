#pragma once

#include <cstdint>
#include <vector>
#include <array>

namespace Engine
{
using namespace std;

// 설명용 CPU 모형. NGX 또는 DLSS의 내부 알고리즘을 구현하지 않는다.
class MuseumSimulation final
{
public:
    struct Settings
    {
        int input_width{32};
        float position{}; // 출력 픽셀 단위의 장면 이동
        float movement{2.0f}; // 이전 -> 현재 이동, 출력 픽셀 단위
        float history_weight{0.5f};
        bool reproject{true};
        bool jitter{true};
    };
    struct Image
    {
        int width{};
        int height{};
        vector<float> pixels;
    };
    enum class View { Reference, Nearest, Bilinear, Previous, Temporal, Count };

    void update(const Settings& settings);
    const Image& image(View view) const { return m_images[static_cast<int>(view)]; }
    vector<uint32_t> rgba(View view) const;
    static float sample(const Image& image, float x, float y, bool linear);
    static bool verify();
    const vector<array<float, 6>>& exercise_inputs(int room) const { return m_exercise_inputs[room]; }

private:
    static float scene(float x, float y, float position);
    static Image render_input(int width, float position, float jitter_x, float jitter_y);
    Image m_images[static_cast<int>(View::Count)];
    array<vector<array<float, 6>>, 3> m_exercise_inputs;
};
}

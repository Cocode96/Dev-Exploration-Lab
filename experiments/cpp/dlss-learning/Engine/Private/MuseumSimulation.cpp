#include "MuseumSimulation.h"

#include <algorithm>
#include <cmath>

namespace Engine
{
float MuseumSimulation::scene(float x, float y, float position)
{
    x -= position;
    // 연속 좌표의 도형을 각 해상도에서 독립적으로 샘플한다.
    const bool circle = (x - 42) * (x - 42) + (y - 35) * (y - 35) < 18 * 18;
    const bool diagonal = abs(y - (0.45f * x + 4)) < 0.7f;
    const bool bars = x > 76 && x < 112 && y > 18 && y < 55
        && static_cast<int>(floor(x)) % 4 == 0;
    return circle || diagonal || bars ? 0.95f : 0.06f;
}

MuseumSimulation::Image MuseumSimulation::render_input(int width, float position,
    float jitter_x, float jitter_y)
{
    Image result{width, width * 9 / 16, {}};
    result.pixels.resize(static_cast<size_t>(result.width * result.height));
    for (int y = 0; y < result.height; ++y)
        for (int x = 0; x < result.width; ++x)
            result.pixels[static_cast<size_t>(y * width + x)] = scene(
                (x + 0.5f + jitter_x) * 128 / result.width,
                (y + 0.5f + jitter_y) * 72 / result.height, position);
    return result;
}

float MuseumSimulation::sample(const Image& image, float x, float y, bool linear)
{
    const auto pixel = [&](int px, int py)
    {
        return image.pixels[static_cast<size_t>(clamp(py, 0, image.height - 1) * image.width
            + clamp(px, 0, image.width - 1))];
    };
    if (!linear) return pixel(static_cast<int>(floor(x + 0.5f)), static_cast<int>(floor(y + 0.5f)));
    const int x0 = static_cast<int>(floor(x));
    const int y0 = static_cast<int>(floor(y));
    const float fx = x - x0, fy = y - y0;
    return lerp(lerp(pixel(x0, y0), pixel(x0 + 1, y0), fx),
        lerp(pixel(x0, y0 + 1), pixel(x0 + 1, y0 + 1), fx), fy);
}

void MuseumSimulation::update(const Settings& settings)
{
    const int width = settings.input_width <= 16 ? 16 : settings.input_width <= 32 ? 32 : 64;
    const float jitter_x = settings.jitter ? 0.25f : 0;
    const float jitter_y = settings.jitter ? -0.25f : 0;
    const Image current = render_input(width, settings.position, jitter_x, jitter_y);
    const Image previous = render_input(width, settings.position - settings.movement, -jitter_x, -jitter_y);
    for (auto& image : m_images) image = {128, 72, vector<float>(128 * 72)};
    for (auto& inputs : m_exercise_inputs) inputs.resize(128*72);
    for (int y = 0; y < 72; ++y)
        for (int x = 0; x < 128; ++x)
        {
            const auto index = static_cast<size_t>(y * 128 + x);
            const float sx = (x + 0.5f) * width / 128 - 0.5f - jitter_x;
            const float sy = (y + 0.5f) * current.height / 72 - 0.5f - jitter_y;
            const float px = (x + 0.5f) * width / 128 - 0.5f + jitter_x;
            const float py = (y + 0.5f) * previous.height / 72 - 0.5f + jitter_y;
            const float current_value = sample(current, sx, sy, true);
            // 장면 전체가 오른쪽으로 이동하므로 current -> previous 벡터는 -movement.
            const float history_x = px - (settings.reproject ? settings.movement * width / 128 : 0);
            const float history = sample(previous, history_x, py, true);
            // 쌍선형 보간에 필요한 주변 픽셀까지 화면 안에 있어야 이력을 사용한다.
            const bool valid_history = history_x >= 0 && history_x <= previous.width - 1
                && py >= 0 && py <= previous.height - 1;
            const float x0=floor(sx), y0=floor(sy);
            m_exercise_inputs[0][index]={sample(current,x0,y0,false),sample(current,x0+1,y0,false),
                sample(current,x0,y0+1,false),sample(current,x0+1,y0+1,false),sx-x0,sy-y0};
            m_exercise_inputs[1][index]={current_value,history,valid_history?settings.history_weight:0,0,0,0};
            m_exercise_inputs[2][index]={float(x),settings.movement,0,0,0,0};
            m_images[static_cast<int>(View::Reference)].pixels[index] = scene(x + 0.5f, y + 0.5f, settings.position);
            m_images[static_cast<int>(View::Nearest)].pixels[index] = sample(current, sx, sy, false);
            m_images[static_cast<int>(View::Bilinear)].pixels[index] = current_value;
            m_images[static_cast<int>(View::Previous)].pixels[index] = sample(previous, px, py, true);
            m_images[static_cast<int>(View::Temporal)].pixels[index] = valid_history
                ? lerp(current_value, history, clamp(settings.history_weight, 0.0f, 1.0f)) : current_value;
        }
}

vector<uint32_t> MuseumSimulation::rgba(View view) const
{
    const auto& source = image(view);
    vector<uint32_t> result(source.pixels.size());
    for (size_t index = 0; index < result.size(); ++index)
    {
        const auto value = static_cast<uint32_t>(round(clamp(source.pixels[index], 0.0f, 1.0f) * 255));
        result[index] = 0xff000000u | (value << 16) | (value << 8) | value;
    }
    return result;
}

bool MuseumSimulation::verify()
{
    const Image corners{2, 2, {0, 1, 1, 0}};
    if (abs(sample(corners, 0.5f, 0.5f, true) - 0.5f) > 0.00001f
        || sample(corners, 1, 0, false) != 1 || sample(corners, -10, -10, true) != 0) return false;
    MuseumSimulation simulation;
    Settings settings;
    settings.jitter = false;
    settings.movement = 0;
    simulation.update(settings);
    if (simulation.image(View::Temporal).pixels != simulation.image(View::Bilinear).pixels) return false;
    settings.movement = 8;
    settings.history_weight = 0;
    simulation.update(settings);
    if (simulation.image(View::Temporal).pixels != simulation.image(View::Bilinear).pixels) return false;
    settings.history_weight = 0.5f;
    simulation.update(settings);
    const auto aligned = simulation.image(View::Temporal).pixels;
    const auto current = simulation.image(View::Bilinear).pixels;
    // 8 output pixels == 2 input pixels: exact translation, no new visibility except left border.
    // 현재 쌍선형 보간도 입력 경계에 잘리지 않는 내부 영역에서 비교한다.
    // 이전 화면에만 존재했던 화면 밖 정보는 현재의 경계 clamp와 다를 수 있다.
    for (int y = 2; y < 70; ++y)
        for (int x = 2; x < 126; ++x)
        {
            const auto index = static_cast<size_t>(y * 128 + x);
            if (abs(aligned[index] - current[index]) > 0.00001f) return false;
        }
    settings.reproject = false;
    simulation.update(settings);
    if (simulation.image(View::Temporal).pixels == aligned) return false;
    settings.reproject = true;
    settings.jitter = true;
    simulation.update(settings);
    for (int view = 0; view < static_cast<int>(View::Count); ++view)
    {
        const auto& image = simulation.image(static_cast<View>(view));
        if (image.pixels.size() != 128 * 72 || simulation.rgba(static_cast<View>(view)).size() != image.pixels.size()) return false;
        for (float value : image.pixels) if (!isfinite(value) || value < 0 || value > 1) return false;
    }
    for (int width : {16, 32, 64})
        for (float movement : {-8.0f, 8.0f})
        {
            settings.input_width = width;
            settings.movement = movement;
            settings.jitter = false;
            simulation.update(settings);
            const auto& temporal = simulation.image(View::Temporal).pixels;
            const auto& bilinear = simulation.image(View::Bilinear).pixels;
            for (int y = 4; y < 68; ++y)
                for (int x = 4; x < 124; ++x)
                {
                    const auto index = static_cast<size_t>(y * 128 + x);
                    if (abs(temporal[index] - bilinear[index]) > 0.00001f) return false;
                }
        }
    return true;
}
}

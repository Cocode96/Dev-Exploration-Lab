#pragma once
#include <array>

namespace Client
{
class MuseumCourse final
{
  public:
    struct Lesson
    {
        const char *title;
        const char *principle;
        const char *example;
        const char *observation;
        const char *takeaway;
        int room;
        int exercise; // -1: 설명/관찰 강의
    };
    static const std::array<Lesson, 14> lessons;
};
} // namespace Client

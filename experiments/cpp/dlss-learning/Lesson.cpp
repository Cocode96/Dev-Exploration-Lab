#include "Lesson.h"

NVSDK_NGX_Result read_dlss_availability(NVSDK_NGX_Parameter* parameters, int& available)
{
    // 직접 작성할 구간: 아래 임시 구현을 교체한다.
    // parameters에는 SDK가 조사한 기능 정보가 들어 있다.
    // Get의 반환값은 조회 성공/실패이고, 출력 인자는 조회한 실제 값이다.
    // 키: NVSDK_NGX_Parameter_SuperSampling_Available
    // 힌트: int 값을 받는 Get(const char* key, int* output) 오버로드를 찾는다.
    // main.cpp에서 성공/실패와 available의 값을 따로 처리한다.
    static_cast<void>(parameters);
    available = 0;
    return NVSDK_NGX_Result_FAIL_NotImplemented;
}

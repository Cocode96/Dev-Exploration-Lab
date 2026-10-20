# 학습과 직접 실습

출시할 게임에 필요한 기능을 먼저 고르고, 개념 학습과 직접 구현을 연결합니다. 한 기능의 실습, 검증, 모듈화와 게임 적용을 연결한 뒤 다음 기능으로 넘어갑니다.

## 기존 학습의 시작점

| 주제 | 실습 위치 | 게임 기능으로 연결할 내용 |
|---|---|---|
| 샘플링과 시간 재구성 | [DLSS 학습 전시관과 SDK 실습](../../experiments/cpp/dlss-learning/README.md) | 보간, 모션 벡터, 깊이와 이력 관리. 전시관의 교육용 필터와 실제 DLSS 연결은 별도 단계 |
| 게임 루프와 시간 간격 | [Game Loop Timestep](../../experiments/cpp/game-loop/timestep/README.md) | 고정 갱신, 렌더 보간과 충돌 조건 |
| 프레임 내 갱신 순서 | [Game Loop Update Order](../../experiments/cpp/game-loop/update-order/README.md) | 이동, 포즈, 무기와 카메라의 데이터 갱신 순서 |
| 객체 수명과 풀링 | [Game Loop Object Lifecycle](../../experiments/cpp/game-loop/object-lifecycle/README.md) | 즉시/지연 회수와 풀 재사용, 한국어 단계 비교와 설명 팝업 |
| 충돌 후보, 로딩과 입력 재생 | [게임 루프 실험 목록](../../experiments/cpp/game-loop/README.md) | 공간 격자, 프레임별 업로드 분산과 틱 기록/재생 |
| DX11 장면과 주민 이동 | [Village Scene](../../experiments/cpp/village-scene/README.md) | 장면 렌더링과 경로 이동, 소비 프로젝트 연결 |

이 표는 이미 존재하는 실습의 탐색 목록이며, 전부 순서대로 학습해야 한다는 과제 목록은 아닙니다.

## 한 기능의 진행 순서

1. 대상 게임에서 필요한 기능과 원하는 플레이 동작을 적습니다.
2. 필요한 개념을 작은 수치와 화면 예제로 확인합니다.
3. 준비된 실행 환경에서 핵심 로직을 직접 작성합니다. 막히는 부분은 힌트, 리뷰와 디버깅으로 해결합니다.
4. 기대값과 실제값, 화면 결과와 실패 조건을 검증하고 실험 폴더에 근거를 남깁니다.
5. 재사용할 부분의 입력, 출력, 의존성과 수명을 정리해 [모듈 목록](../modules/README.md)에 연결합니다.
6. 실제 게임에 붙여 [통합 결과](../integrations/README.md)를 기록합니다.

코드 초안과 수치/화면 검사 결과는 각 실습의 기존 저장 위치를 사용합니다. 프로젝트를 단계별 폴더로 반복 이동하거나 원본 소스를 복사하지 않습니다.

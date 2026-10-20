# 게임 루프 비교 실험

게임 루프의 여섯 주제를 같은 UI로 관찰하고 실제 측정과 원시 결과를 비교합니다. 실행 가능한 각 실험과 공통 UI 소스를 한 위치에서 관리합니다.

| 실험 | 실행과 코드 |
|---|---|
| 시간 간격과 렌더 보간 | [timestep](timestep/README.md) |
| 프레임 내 갱신 순서 | [update-order](update-order/README.md) |
| 객체 수명과 풀링 | [object-lifecycle](object-lifecycle/README.md) |
| 충돌 후보 탐색 | [collision-broadphase](collision-broadphase/README.md) |
| 리소스 읽기와 GPU 업로드 | [resource-loading](resource-loading/README.md) |
| 틱 입력 기록과 재생 | [input-replay](input-replay/README.md) |
| 공통 UI와 Win32/DX11 기반 | [common](common/README.md) |

각 실험의 `Build.ps1`, `Package.ps1`, `Verify-Package.ps1`은 해당 앱을 대상으로 합니다. `reports/reference/`는 보존할 측정과 화면 자료, `build/`와 `dist/`는 Git에서 제외하는 생성물입니다.

여섯 앱을 함께 실행할 배포본은 [릴리즈 안내](../../../releases/game-loop/README.md), 실제 검증 범위는 [검증 기록](../../../releases/game-loop/VALIDATION.md)에 있습니다. [전체 실험 목록](../../README.md)에서 다른 실험을 찾을 수 있습니다.

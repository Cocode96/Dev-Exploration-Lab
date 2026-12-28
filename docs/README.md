# 문서 목록

여러 프로젝트를 연결하는 학습 안내, 질문의 결론, 재사용 계약과 적용 기록을 모읍니다. 실행 코드와 빌드 방법, 화면 및 원시 측정 결과는 해당 실험이나 도구 폴더에서 함께 관리합니다.

| 문서 | 찾는 내용 |
|---|---|
| [현황표](STATUS.md) | 실험, 모듈, 도구, 릴리즈와 질문의 상태와 다음 할 일 |
| [학습 안내](learning/README.md) | 개념 학습과 직접 실습의 시작점 |
| [질문과 검증 결론](questions/README.md) | 원래 가설, 실험 방법, 결과 해석과 한계 |
| [모듈 사용 안내](modules/README.md) | 실제 소스, 입력/출력, 의존성과 재사용 근거 |
| [적용 기록](integrations/README.md) | 소비 프로젝트의 연결과 검증 결과 |

## 문서 위치 변경

2026-10-12에 루트의 `learning/`, `questions/`, `modules/`, `integrations/`를 각각 이 폴더 아래로 옮겼습니다. 문서 내부 링크와 저장소의 참조를 함께 갱신했습니다. `experiments/`, `tools/`의 실행 프로젝트, 소스와 측정 자료 경로는 유지합니다.

현재 `modules/`는 재사용 안내 문서입니다. 실제 독립 소스를 분리할 때만 저장소 루트에 코드용 `modules/`를 만듭니다. 실행 프로젝트를 학습/검증 단계마다 옮기거나 복사하지 않습니다.

## 현재 소스 배치

2026-10-20에는 최신 main에서 게임 루프와 실행 경로를 정리했습니다. 기본 체크아웃 `Dev-Exploration-Lab`에서 최신 소스와 패키지를 함께 찾을 수 있습니다. 이력과 다른 작업의 체크아웃은 유지합니다.

| 이전 위치 | 현재 위치 |
|---|---|
| `experiments/cpp/game-loop-<주제>/` | `experiments/cpp/game-loop/<주제>/` |
| `experiments/cpp/game-loop-common/` | `experiments/cpp/game-loop/common/` |
| 공통 UI 폴더의 통합 패키징과 버전 | `releases/game-loop/` |
| `experiments/cpp/windows/dll/q004-runtime-renderer-swap/` | `experiments/cpp/runtime-renderer-swap/` |
| `experiments/python/benchmark-runner/`의 이동 안내 | 실제 도구 `tools/benchmark-runner/`로 직접 연결 |
| `experiments/reports/`의 이동 안내 | 실제 기록 `experiments/cpp/dx11-update-break-even/reports/reference/update-baseline/`로 직접 연결 |

빈 `experiments/web/`과 위 이동 안내 전용 폴더는 제거했습니다. 원시 측정, 스크린샷과 외부 라이브러리는 원본을 보존했습니다. DLSS, Village Scene과 WBOIT의 기존 직접 연결은 유지하며 클래스별 파일을 임의로 다른 프로젝트에 분산하지 않습니다. `build/`, `x64/`, `dist/`는 소스가 아닌 생성물입니다. 이전 배포본은 복구에 사용할 수 있으므로 남깁니다.

이동 전 559개 추적 파일을 대조해 509개는 바이트가 같고, 변경은 문서, 버전, 경로 설정과 패키징에 한정했습니다. 이동 안내 파일 2개는 제거했고 C++ 구현, 원시 측정과 이미지가 바뀌지 않았음을 해시로 확인했습니다. 문서의 로컬 경로 210개와 PowerShell 구문 검사를 통과했습니다. 사용자의 미커밋 `DlssLearning.sln`도 원래 해시를 유지합니다.

Game Loop Labs 1.0.1과 Windows 배포판 1.1.1을 새 경로에서 Release 빌드하고 ZIP의 해시, 압축 해제 후 실행, 측정 결과 및 오류 처리를 검증했습니다. 게임 루프 여섯 앱의 검증과 Windows 패키지 115개 payload 해시 확인을 통과했습니다. 새 GUI 조작 검증은 하지 않았으며 기존 화면 자료와 이번 실행 검증을 구분합니다. 검증 로그는 루트 `dist/`의 각 ZIP 옆 `.verification.txt`에 있습니다.

[실험 목록](../experiments/README.md) / [개발 도구](../tools/README.md) / [Windows 릴리즈](../releases/windows/README.md) / [저장소 홈](../README.md)

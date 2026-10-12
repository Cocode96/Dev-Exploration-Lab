# 실험 목록

실행 코드, 실험 조건과 결과는 각 실험 폴더에서 함께 관리합니다. 이 목록은 현재 통합된 실험의 진입점입니다. 측정 수치는 연결된 기록의 환경과 버전을 기준으로 읽습니다.

## 현재 통합된 실험

| 실험 | 확인하는 내용 | 실행과 근거 |
|---|---|---|
| DLSS 학습 전시관 | 샘플링, 지터, 모션 벡터와 프레임 이력 | [실행과 강의](cpp/dlss-learning/README.md). 교육용 시간 필터와 미완성 DLSS SDK 실습을 구분 |
| 투명 렌더링 비교 | 알파 블렌딩, Z 정렬과 WBOIT의 화면 및 비용 | [실험 안내](cpp/dx11-wboit-benchmark/README.md), [기준 측정](cpp/dx11-wboit-benchmark/reports/reference/) |
| Update 병렬 처리 | CPU 단일, 작업 스레드와 Compute Shader의 손익분기점 | [실험 안내](cpp/dx11-update-break-even/README.md), [기준 측정](cpp/dx11-update-break-even/reports/reference/update-baseline/README.md), [Q005 결론](../questions/game-development/q005-update-parallel-break-even/README.md) |
| 런타임 렌더러 DLL | 렌더러 경계와 DLL 교체 | [실행 안내](cpp/windows/dll/q004-runtime-renderer-swap/README.md), [Q004 결론](../questions/game-development/q004-runtime-renderer-dll-swap/README.md) |
| 게임 루프 시간 간격 | 가변 dt, 고정 갱신과 보간 | [실험 안내](cpp/game-loop-timestep/README.md), [검증 기록](cpp/game-loop-timestep/reports/reference/2026-10-03/VALIDATION.md) |
| 게임 루프 갱신 순서 | 이동, 포즈, 무기와 카메라의 데이터 의존성 | [실험 안내](cpp/game-loop-update-order/README.md), [검증 기록](cpp/game-loop-update-order/reports/reference/2026-10-04/VALIDATION.md) |
| Village Scene | DX11 장면, 주민과 카메라 경로 | [소스와 독립 데모](cpp/village-scene/README.md), [모듈 안내](../modules/village-scene/README.md) |

측정을 반복 실행하는 [Python benchmark runner](python/benchmark-runner/README.md)는 기존 경로에서 유지하며 [도구 목록](../tools/README.md)에서도 찾을 수 있습니다.

## 별도 브랜치의 실험

2026-10-12 로컬 Git 확인 기준입니다. 아래 코드는 `main`의 통합 완료 목록에 포함하지 않습니다. 브랜치별 실행 검증과 릴리즈 갱신은 해당 작업에서 수행합니다.

| 작업 | 브랜치 | 통합 전 확인할 범위 |
|---|---|---|
| 보스 AI 환경과 리그 학습 | `feature/boss-league-training` | `feature/topdown-qlearning-arena`와 같은 커밋을 가리키지만, 리그 작업 폴더에는 별도의 미커밋 변경이 있음. 선행 Q004/WBOIT 변경도 포함 |
| 렌더러 실험 확장 | `feature/interactive-lab-benchmarks` | 보스 AI 브랜치에 포함된 선행 변경. Q004 이펙트와 WBOIT 비교 기능을 함께 검토 |
| WBOIT 구조 정리 | `feature/Cocode96/wboit-visual-performance-benchmark` | 별도 계열의 구조 변경. 위 확장 브랜치와 중복 영역 대조 필요 |
| Bone Palette 측정 | `feature/Cocode96/q005-measurement-metrics` | 기존 측정 지표 커밋은 동등한 패치가 이미 통합됨. 추가 Bone 구현과 결과는 미통합 |
| WBOIT 설정 추천 | `feature/Cocode96/wboit-mode-recommender` | Python 기준 실험과 데이터 분할별 평가. [관련 토론](https://github.com/Cocode96/Dev-Exploration-Lab/discussions/19) |

## 파일 배치

- 실행 코드와 빌드/실행 스크립트는 `cpp/<실험>/` 또는 `python/<실험>/`에 둡니다.
- 반복 생성되는 빌드와 실행 결과는 각 프로젝트의 `.gitignore`로 제외합니다.
- 검토해 보존할 측정 자료는 해당 실험의 `reports/reference/<실험 조건 또는 기록명>/`에 두고 조건, 해석과 한계를 연결합니다.
- 화면과 설명 자료는 기존 프로젝트의 `Docs/`, `docs/` 또는 기준 측정 폴더를 사용합니다. 디렉터리 이름만 통일하기 위해 경로를 바꾸지 않습니다.
- 실험의 소스를 학습, 모듈, 통합 폴더에 복사하지 않고 원본으로 연결합니다.

[학습 안내](../learning/README.md) / [재사용 모듈](../modules/README.md) / [개발 도구](../tools/README.md) / [저장소 홈](../README.md)

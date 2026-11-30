# 실험 목록

실행 코드, 실험 조건과 결과는 각 실험 폴더에서 함께 관리합니다. 이 목록은 현재 통합된 실험의 진입점입니다. 측정 수치는 연결된 기록의 환경과 버전을 기준으로 읽습니다.

## 현재 통합된 실험

| 실험 | 확인하는 내용 | 실행과 근거 |
|---|---|---|
| FastAPI / C# 실시간 서버 | 같은 모의 게임의 WebSocket 입력 RTT, 방 상태 전송 지연, 처리량과 자원 사용량 | [독립 실험과 재현 방법](python/realtime-server-benchmark/README.md), [측정 보고서](python/realtime-server-benchmark/REPORT.md) |
| Qwen C++ 게임 코드 추가 학습 | 4B 모델의 QLoRA, C++ 코드 질의, 대화의 자동 기억과 정정 사례 학습 | [실행 안내](python/qwen-game-finetuning/README.md). 예제 실행 검증과 게임 제작 성능 평가를 구분 |
| DLSS 학습 전시관 | 샘플링, 지터, 모션 벡터와 프레임 이력 | [실행과 강의](cpp/dlss-learning/README.md). 교육용 시간 필터와 미완성 DLSS SDK 실습을 구분 |
| 투명 렌더링 비교 | 알파 블렌딩, Z 정렬과 WBOIT의 화면 및 비용 | [실험 안내](cpp/dx11-wboit-benchmark/README.md), [기준 측정](cpp/dx11-wboit-benchmark/reports/reference) |
| Update 병렬 처리 | CPU 단일, 작업 스레드와 Compute Shader의 손익분기점 | [실험 안내](cpp/dx11-update-break-even/README.md), [기준 측정](cpp/dx11-update-break-even/reports/reference/update-baseline/README.md), [Q005 결론](../docs/questions/game-development/q005-update-parallel-break-even/README.md) |
| 런타임 렌더러 DLL | 렌더러 경계와 DLL 교체 | [실행 안내](cpp/runtime-renderer-swap/README.md), [Q004 결론](../docs/questions/game-development/q004-runtime-renderer-dll-swap/README.md) |
| 게임 루프 시간 간격 | 가변 dt, 고정 갱신과 보간 | [실험 안내](cpp/game-loop/timestep/README.md), [검증 기록](cpp/game-loop/timestep/reports/reference/2026-10-03/VALIDATION.md) |
| 게임 루프 갱신 순서 | 이동, 포즈, 무기와 카메라의 데이터 의존성 | [실험 안내](cpp/game-loop/update-order/README.md), [검증 기록](cpp/game-loop/update-order/reports/reference/2026-10-04/VALIDATION.md) |
| 게임 루프 객체 수명 | 즉시/지연 회수와 풀링 | [실험 안내](cpp/game-loop/object-lifecycle/README.md) |
| 게임 루프 충돌 후보 | 전체 쌍과 공간 격자 | [실험 안내](cpp/game-loop/collision-broadphase/README.md) |
| 게임 루프 리소스 로딩 | 파일 읽기, 디코딩과 GPU 업로드 | [실험 안내](cpp/game-loop/resource-loading/README.md) |
| 게임 루프 입력 재생 | 틱 입력과 seed의 기록/재생 | [실험 안내](cpp/game-loop/input-replay/README.md) |
| Village Scene | DX11 장면, 주민과 카메라 경로 | [소스와 독립 데모](cpp/village-scene/README.md), [모듈 안내](../docs/modules/village-scene/README.md) |
| Unreal FF7 헤어 맵 | 원본 UV 유지, C/A/N/M/O/NB의 조명 반응 | [실행과 맵 연결](unreal/ff7-hair-lab/README.md). 클라우드 정적 비교이며 원작 셰이더 재현은 아님 |

측정을 반복 실행하는 [Python benchmark runner](../tools/benchmark-runner/README.md)는 공용 도구이므로 `tools/benchmark-runner/`로 이동했습니다.

여섯 게임 루프 실험의 [공통 진입점](cpp/game-loop/README.md)과 [통합 패키지](../releases/game-loop/README.md)를 제공합니다. 실험 내부의 `common/`은 공통 UI 소스이며 별도 비교 실험이 아닙니다.

## 통합 확인

2026-10-12에 보스 AI, WBOIT 확장과 구조 정리, Bone Palette 및 WBOIT 추천 기준 실험을 통합했다. 보스 AI의 별도 작업 폴더에 있던 리그 코드는 원본 파일을 보존하고 이 저장소에서 검증했다. 브랜치와 로컬 작업 폴더는 자동 삭제하지 않았다.

| 추가 통합 실험 | 코드와 검증 |
|---|---|
| 보스 AI와 비대칭 리그 학습 | [실행 안내](cpp/qlearning-boss-arena/README.md), [리그 계약](cpp/qlearning-boss-arena/docs/LEAGUE.md), [검증 기록](cpp/qlearning-boss-arena/docs/VALIDATION.md) |
| WBOIT 설정 추천 | [Python 실험](python/wboit-mode-recommender/README.md). 기존 제작자의 선택을 재현하는 기준 실험이며 렌더링 품질 평가 모델이 아님 |
| Bone Palette 작업 분할 | [2026-10-12 측정](cpp/dx11-update-break-even/reports/reference/2026-10-12-integration/README.md). 부모-자식 계층 갱신을 제외한 행렬 계산 |

실제 Release 실행, 패키지 압축 해제와 남은 한계는 [통합 검증 기록](../releases/windows/VALIDATION.md)에 정리했다. 로컬 통합은 원격 공개나 제품 배포를 뜻하지 않는다.

## 파일 배치

- 실행 코드와 빌드/실행 스크립트는 `cpp/<실험>/`, `python/<실험>/` 또는 `unreal/<실험>/`에 둡니다.
- 반복 생성되는 빌드와 실행 결과는 각 프로젝트의 `.gitignore`로 제외합니다.
- 검토해 보존할 측정 자료는 해당 실험의 `reports/reference/<실험 조건 또는 기록명>/`에 두고 조건, 해석과 한계를 연결합니다.
- 화면과 설명 자료는 기존 프로젝트의 `Docs/`, `docs/` 또는 기준 측정 폴더를 사용합니다. 디렉터리 이름만 통일하기 위해 경로를 바꾸지 않습니다.
- 실험의 소스를 학습, 모듈, 통합 폴더에 복사하지 않고 원본으로 연결합니다.

[학습 안내](../docs/learning/README.md) / [재사용 모듈](../docs/modules/README.md) / [개발 도구](../tools/README.md) / [저장소 홈](../README.md)

# 연구소 현황표

2026-12-28에 로컬 `main` 11da35d와 작업 브랜치, GitHub의 브랜치, 릴리즈와 Discussions를 대조했다. 각 실험의 결과는 기존 기록을 옮긴 것이며 이번에 다시 실행한 것은 표시한 두 개뿐이다.

- **상태**: `완료`는 정한 범위의 코드와 검증 기록이 있음. `진행 중`은 남은 작업이 분명함. `멈춤`은 최근 작업이 없고 다음 결정이 필요함.
- **미공개**: 최신 내용이 GitHub `main`에 없음. 상태와 별개로 적는다.
- 로컬 `main`은 GitHub보다 163개 커밋 앞서고 2개 뒤에 있다. 뒤의 2개는 #25와 그 되돌림 #26이다.

## 실험

| 이름 | 상태 | 공개 | 다음 할 일 |
|---|---|---|---|
| [게임 루프 여섯 실험](../experiments/cpp/game-loop/README.md) | 완료. 갱신 순서와 입력 재생은 이번에 재실행 | 미공개 | Lab Console에서 갱신 순서부터 사람 확인 |
| [보스 AI와 리그 학습](../experiments/cpp/qlearning-boss-arena/README.md) | 진행 중. 짧은 기능 검증까지 | 이전 버전만 공개 브랜치에 있음 | 별도 작업 폴더의 미커밋 17개를 통합본과 비교, 장기 학습 평가 |
| [DLSS 학습 전시관](../experiments/cpp/dlss-learning/README.md) | 진행 중. 전시관 완료, 실제 SDK 실습 미완성 | 미공개 | SDK 실습을 이어갈지 결정 |
| [투명 렌더링 비교](../experiments/cpp/dx11-wboit-benchmark/README.md) | 완료 | 공개 | 새 질문이 생길 때 다시 열기 |
| [Update 병렬 처리](../experiments/cpp/dx11-update-break-even/README.md) | 완료 | 공개. 10월 추가분은 미공개 | #14에 결론을 연결할지 결정 |
| [런타임 렌더러 DLL](../experiments/cpp/runtime-renderer-swap/README.md) | 완료 | 이전 경로로 공개 | 새 경로 공개 여부 결정 |
| [WBOIT 설정 추천](../experiments/python/wboit-mode-recommender/README.md) | 멈춤. 안정적인 추천 성능을 얻지 못함 | 미공개 | 실패 결과를 결론으로 닫을지 결정 |
| [FastAPI / C# 실시간 서버](../experiments/python/realtime-server-benchmark/README.md) | 완료. 모의 게임 기준 | 미공개 | 공개 전 결과 파일의 로컬 경로 정리 |
| [Qwen 게임 코드 학습](../experiments/python/qwen-game-finetuning/README.md) | 진행 중. 뚜렷한 개선은 미확인 | 미공개 | 평가 문제를 정하고 계속할지 판단 |
| [개인 작업 기억](../experiments/python/personal-work-context/README.md) | 완료. 로컬 0.1.0 | 미공개 | 공개할 필요가 있는지 결정 |
| [FF7 카메라와 헤어 (Unity)](../experiments/unity/ff7-camera-lab/README.md) | 진행 중. 0.5.4 | 미공개 | 캐릭터 화면의 공개 가능 여부를 먼저 판단 |
| [FF7 헤어 맵 (Unreal)](../experiments/unreal/ff7-hair-lab/README.md) | 완료. 정적 비교 범위 | 미공개 | 위와 같음 |

## 모듈과 도구

| 이름 | 상태 | 공개 | 다음 할 일 |
|---|---|---|---|
| [입력 기록과 재생](modules/input-replay/README.md) | 완료. 별도 프로그램에 붙여 자동 검사 통과 | 미공개 | 사람 확인, 실제 게임에 붙여 보기 |
| [Village Scene](modules/village-scene/README.md) | 완료. 두 프로그램에서 사용 | 미공개 | Lab Console 다음 항목 후보 |
| [Lab Console](../tools/lab-console/README.md) | 진행 중. 0.1.0 첫 버전 | 미공개 | 직접 써 본 뒤 불편한 점 반영 |
| [Effect Tool](../tools/effect-tool/README.md) | 멈춤. 외부 엔진 폴더가 있어야 빌드 | 미공개 | 독립 실행이 필요한지 결정 |
| [Binary Packer](../tools/sb-packer/README.md) | 완료 | 공개, 릴리즈 있음 | 병합하지 않은 이전 브랜치 정리 여부 결정 |
| [Benchmark runner](../tools/benchmark-runner/README.md) | 완료 | 이전 경로로 공개 | 유지 |
| Unity 타일 맵 도구 | 진행 중. 별도 브랜치의 커밋 4개 | 미공개, `main`에도 없음 | 검토 후 병합할지 결정 |

## 릴리즈

| 묶음 | 최신 | 위치 |
|---|---|---|
| Binary Packer | 1.1.0 | GitHub. 단, 'Latest' 표시는 1.0.0에 있음 |
| Dev Exploration Lab Windows | 1.1.1 | 로컬만 |
| Game Loop Labs | 1.0.1 | 로컬만 |
| Lab Console | 0.1.0 | 로컬만 |
| Realtime Server Benchmark | 1.0.2 | 로컬만 |
| Qwen Game Finetuning | 0.6.2 | 로컬만 |
| Personal Work Context | 0.1.0 | 로컬만 |
| FF7 Camera Lab | 0.5.4 | 로컬만 |

## 질문

답변으로 채택한 글은 아직 없다.

| 구분 | Discussion | 다음 할 일 |
|---|---|---|
| 외부 답변에 답글 없음 | #13 중첩 ParallelFor | 답글 초안 준비됨. 가장 먼저 추천 |
| 외부 답변에 답글 없음 | #7 Bone 계층, #24 FastAPI 예외, #2, #3, #5 Python | #7, #24 순서로 검토 |
| 답글까지 진행 | #6 Python list | 답변 채택 여부 결정 |
| 외부 댓글 없음 | #4 렌더러 DLL, #8 super(), #12 Context, #14 병렬 Update, #19 WBOIT 추천, #23 보스 AI | #4와 #14는 저장소의 결론을 연결해 정리 |

## 지금 필요한 결정

1. 쌓인 163개 커밋을 어디까지 공개할지. 실시간 서버와 Qwen 기록에는 로컬 경로가 있고, FF7 화면은 저작권 판단이 필요하다.
2. Unity 타일 맵 도구와 보스 AI의 미커밋 변경을 이어갈지.
3. 멈춘 WBOIT 추천과 Effect Tool을 닫을지, 다음 질문으로 남길지.

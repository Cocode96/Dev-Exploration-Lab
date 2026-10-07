# Dev Exploration Lab

[![GitHub Discussions](https://img.shields.io/github/discussions/Cocode96/Dev-Exploration-Lab?logo=github&label=Discussions)](https://github.com/Cocode96/Dev-Exploration-Lab/discussions)
[![PRs Welcome](https://img.shields.io/badge/PRs-welcome-3fb950.svg)](CONTRIBUTING.md)
[![Main Branch](https://img.shields.io/badge/main-protected-8957e5.svg?logo=github)](https://github.com/Cocode96/Dev-Exploration-Lab/branches)
[![Languages](https://img.shields.io/badge/language-Korean%20%7C%20English-58a6ff.svg)](#english)

> 게임 개발과 AX 기술에 관한 질문을 재현 가능한 실험으로 검증하고, 그 결과를 실제 프로젝트에 다시 적용합니다.<br>
> Reproducible experiments in game development and AX, carried back into real projects.

[학습 시작](learning/README.md) | [모듈](modules/README.md) | [게임 통합](integrations/README.md) | [실험](#실험) | [질문하기](https://github.com/Cocode96/Dev-Exploration-Lab/discussions/categories/q-a) | [검증된 질문](questions/README.md) | [기여 가이드](CONTRIBUTING.md) | [English](#english)

## 이 저장소가 다루는 것

게임 클라이언트 프로그래머의 관점에서 다음 주제를 직접 구현하고 측정합니다.

- C++, DirectX, 렌더링 구조와 그래픽스 최적화
- Unity와 게임 클라이언트 구조
- Python 기반 측정 도구와 개발 자동화
- AI Agent와 게임 개발 AX 파이프라인
- 객체 모델, 메모리, 운영체제 등 구현에 연결되는 CS 주제

단순히 개념을 정리하는 데서 끝내지 않습니다. 궁금한 점을 작은 실험으로 분리하고, 동일한 조건에서 결과를 비교한 뒤, 유효한 결론을 원래 게임 프로젝트와 개발 도구에 다시 적용하는 것이 목표입니다.

## 연구 흐름

```text
게임에 필요한 기능 → 개념 학습 → 직접 실습 → 검증 → 모듈화 → 게임 통합과 플레이 검증
```

1. 출시할 게임에서 필요한 기능과 확인할 사용자 흐름을 정합니다.
2. [learning/](learning/README.md)에서 해당 개념과 기존 실습을 찾아 핵심 코드를 직접 작성합니다. 환경과 최소 뼈대, 힌트와 리뷰는 학습을 지원하는 역할입니다.
3. `experiments/`에서 수치 검사와 화면 관찰로 동작을 확인하고 조건, 결과와 한계를 보존합니다.
4. 재사용할 기능은 [modules/](modules/README.md)에 사용법, 의존성, 초기화/해제와 검증 근거를 연결합니다.
5. [integrations/](integrations/README.md)에 대상 게임의 실제 코드 위치와 통합 결과를 연결하고 플레이 흐름에서 다시 검증합니다.

한 기능을 이 흐름으로 마친 뒤 다음 기능으로 넘어갑니다. 모듈의 독립 실행 성공과 게임 통합 완료는 구분합니다. 질문과 가설은 기존 [Discussions](https://github.com/Cocode96/Dev-Exploration-Lab/discussions/categories/q-a) 흐름을 계속 사용합니다.

실패한 가설도 보존합니다. 결과를 재현할 수 있고 다음 판단에 도움이 된다면 의미 있는 기록으로 취급합니다.

## 도구

- [Effect Tool](tools/effect-tool/README.md), Point/Quad/Trail/Mesh 이펙트를 편집하고 로컬 이미지 폴더를 탐색하는 DirectX 11/ImGui 도구

- [Binary Packer](tools/sb-packer/README.md), 파일을 EXE에 드롭해 같은 폴더에 `.sb` 바이너리 컨테이너로 저장하는 C++ 도구. [실행 파일 다운로드](https://github.com/Cocode96/Dev-Exploration-Lab/releases/tag/binary-packer-v1.1.0)

재사용하는 개발 도구는 `tools/`에 모은다. 기존 Python benchmark runner는 현재 `experiments/python/benchmark-runner/`에 있으며, 기존 실험과 문서의 폴더는 아직 이동하지 않았다.

## 실험

### Game development and graphics

- [런타임 렌더러 DLL 교체 구조](questions/game-development/q004-runtime-renderer-dll-swap/README.md)
- [작은 Update의 CPU, 멀티스레드, Compute Shader 손익분기점](questions/game-development/q005-update-parallel-break-even/README.md)
- [게임 루프 시간 간격과 보간](experiments/cpp/game-loop-timestep/README.md), 가변 dt와 고정 120Hz를 18조건에서 비교한 실행 장면 및 원시 측정 결과
- [게임 루프 갱신 순서](experiments/cpp/game-loop-update-order/README.md), 이동/포즈/무기/카메라의 24순열을 144조건에서 비교한 위치 오차 및 입력 버전 기록

### Experiment tooling

- [Python benchmark runner](experiments/python/benchmark-runner/README.md), 반복 실행, 워밍업, CSV 기록을 위한 경량 측정 도구
- [Q004 raw benchmark results](experiments/python/benchmark-runner/reports/q004-dll-architecture-comparison/raw_results.csv)
- [DX11 Update break-even experiment](experiments/cpp/dx11-update-break-even/README.md), CPU 단일 스레드, 작업 스레드, Compute Shader 비교

다음 그래픽스 비교 실험은 같은 장면, 같은 하드웨어, 같은 측정 조건을 우선합니다. 예를 들어 WBOIT와 Z-Sorting은 성능뿐 아니라 교차 반투명 오브젝트, 깊이 복잡도, 시각적 오류를 함께 비교합니다.

## 저장소 구조

```text
learning/      게임에 필요한 기능별 학습과 직접 실습의 시작점
modules/       재사용 모듈의 사용법과 검증 근거, 기존 소스 위치 연결
integrations/  대상 게임/소비 프로젝트의 연결과 플레이 검증 기록
tools/         여러 프로젝트에서 재사용하는 개발 도구
experiments/   실행 가능한 실험 코드, 설정, 원시 측정 결과
questions/     토론을 거쳐 검증한 질문과 결론
```

기존 실행 프로젝트의 경로는 유지합니다. 학습, 모듈과 통합 폴더는 같은 소스를 복사하지 않고 원래 위치로 연결합니다. 새 독립 모듈은 `modules/<module-name>/`에 둘 수 있으며, 제품 코드와 상세 검증 결과는 대상 게임 저장소에서 관리합니다.

## 공개 협업

- 질문과 초기 가설은 Discussion에서 자유롭게 나눕니다.
- 반례, 공식 문서, 프로파일링 결과와 재현 가능한 코드를 환영합니다.
- 검증된 문서와 실험은 작업 브랜치 또는 fork에서 PR로 제안합니다.
- `main` 직접 push와 force push는 허용하지 않습니다.
- 자세한 기준은 [CONTRIBUTING.md](CONTRIBUTING.md)를 따릅니다.

## English

Dev Exploration Lab is a public engineering notebook for reproducible experiments in game development, computer graphics, C++, Python, and AI-assisted development workflows.

The repository follows a practical loop: choose a feature needed by the release game, learn its concepts, implement the core exercise, verify it, make the useful part reusable, and validate it in the game. `learning/`, `modules/`, and `integrations/` provide entry points for this loop. Existing executable projects keep their paths and are linked rather than copied. Discussions hold open questions and hypotheses; experiments preserve code, raw results, and limits. Standalone module verification and successful game integration are recorded separately.

Current work includes runtime renderer DLL architecture experiments and a Python benchmark runner. Planned graphics studies, such as WBOIT versus Z-Sorting, will compare performance and visual correctness under controlled conditions.

Wrong hypotheses are welcome. Reproducibility, evidence, and practical application matter more than being correct on the first try.

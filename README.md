<div align="center">

# Dev Exploration Lab

**게임을 만들며 배우고, 실험한 기술을 다시 쓸 수 있는 코드로 정리합니다.**

C++ / DirectX &nbsp; | &nbsp; Python / AI &nbsp; | &nbsp; Game Development Tools

[![Graphics](https://img.shields.io/badge/Graphics-DirectX_11-58a6ff?style=flat-square)](experiments/cpp/dlss-learning/README.md)
[![Game AI](https://img.shields.io/badge/Game_AI-Python_%2B_PyTorch-ef8b47?style=flat-square)](experiments/cpp/qlearning-boss-arena/README.md)
[![Modules](https://img.shields.io/badge/Reusable-Modules-56c5b5?style=flat-square)](docs/modules/README.md)

[대표 작업](#대표-작업) &nbsp; / &nbsp; [모듈과 도구](#모듈과-도구) &nbsp; / &nbsp; [학습과 실험](#학습과-실험) &nbsp; / &nbsp; [저장소 구조](#저장소-구조) &nbsp; / &nbsp; [English](#english)

</div>

## 이 저장소의 방향

Dev Exploration Lab은 게임 개발에 필요한 기술을 공부하고, 실행 가능한 프로그램으로 만들고, 다른 실험과 게임에서 재사용할 수 있도록 정리하는 개발 공간입니다. C++/DirectX 게임 개발 경험에 Python과 AI를 연결하며 게임 AI, 그래픽스, 엔진 구조와 제작 도구를 다룹니다.

장기적으로는 **사용자의 게임 아이디어를 대화로 구체화하고, 기능과 리소스를 준비해 실행과 수정까지 이어주는 생성형 게임 엔진 AI**를 만들고자 합니다. 검증한 모듈을 선택하고 조립하며, 부족한 부분을 생성한 뒤 실행과 테스트로 확인하는 제작 시스템을 구상하고 있습니다. 전체 시스템은 아직 구상 단계이며, 이 저장소에는 그 기반이 되는 개별 실험, 학습 프로그램과 도구를 쌓고 있습니다.

학습, 필요한 기능의 구현, 기존 동작에 대한 의문 모두 작업의 출발점이 될 수 있습니다. 실행 화면과 코드, 측정 조건과 한계를 함께 남기고, 유용한 부분은 모듈과 도구로 정리합니다. 질문과 토론은 이 과정에서 관찰을 나누고 다음 판단의 근거를 찾는 데 사용합니다.

## 대표 작업

아래 이미지는 각 프로젝트에 보관된 실제 실행 캡처입니다. 캡처 시점의 화면이며, 현재 기능과 실행 방법은 연결된 문서를 기준으로 확인할 수 있습니다.

<table>
<tr>
<td width="50%" valign="top">
<h3>01 / 강화학습 보스 AI</h3>
<a href="experiments/cpp/qlearning-boss-arena/README.md">
<img src="experiments/cpp/qlearning-boss-arena/docs/league-training.png" width="100%" alt="C++ 보스 전투 장면과 Python 학습 곡선을 함께 표시하는 Training Lab">
</a>
<p><strong>C++ / DirectX 11 / Python / PyTorch</strong></p>
<p>C++ 전투 환경을 Python 학습에 연결하고, 학습한 정책을 게임에 불러와 관전하거나 직접 싸웁니다. Q-table, DQN, PPO, discrete SAC를 비교하며 상대와 학습 환경이 행동에 미치는 영향을 살펴봅니다.</p>
<p>보스와 DQN 플레이어의 교대 학습, 동결된 과거 정책 풀과 재개를 구현했습니다. 짧은 기능 검증을 수행했으며 장기 학습 성능은 별도 평가가 필요합니다.</p>
<p><a href="experiments/cpp/qlearning-boss-arena/README.md">코드와 실행 안내</a> / <a href="https://github.com/Cocode96/Dev-Exploration-Lab/discussions/23">실험 관찰과 고찰</a></p>
</td>
<td width="50%" valign="top">
<h3>02 / DLSS 학습 전시관</h3>
<a href="experiments/cpp/dlss-learning/README.md">
<img src="experiments/cpp/dlss-learning/Docs/tutorial.png" width="100%" alt="모션 벡터와 재투영 강의 옆에서 DX11 마을 장면을 관찰하는 학습 전시관">
</a>
<p><strong>C++ / DirectX 11 / ImGui</strong></p>
<p>샘플링, 지터, 모션 벡터, 깊이와 프레임 이력을 14개 강의와 움직이는 장면으로 관찰합니다. C++ 코드 실습에서는 기대 도형과 직접 작성한 코드의 결과를 비교합니다.</p>
<p>화면의 시간 재구성은 교육용 GPU 필터입니다. 실제 DLSS SDK 연동은 별도의 미완성 실습으로 구분합니다.</p>
<p><a href="experiments/cpp/dlss-learning/README.md">강의, 실행과 검증 기록</a> / <a href="experiments/cpp/dlss-learning/Docs/exercise.png">코드 실습 화면</a></p>
</td>
</tr>
<tr>
<td width="50%" valign="top">
<h3>03 / 투명 렌더링 비교</h3>
<a href="experiments/cpp/dx11-wboit-benchmark/README.md">
<img src="experiments/cpp/dx11-wboit-benchmark/reports/reference/2026-09-02-rtx5060-forced-sorting-stress/runtime-ui.png" width="100%" alt="동일한 파티클 장면에서 알파 블렌딩, Z 정렬과 WBOIT를 전환하는 벤치마크">
</a>
<p><strong>DirectX 11 / WBOIT / CPU &amp; GPU 측정</strong></p>
<p>같은 장면에서 일반 알파 블렌딩, CPU Z 정렬과 WBOIT를 비교합니다. 교차하는 투명 물체와 파티클의 그리기 순서를 바꾸며 화면 오류와 처리 비용을 함께 관찰합니다.</p>
<p>독립 합성 장면의 측정 결과이며, 원래 게임에서의 성능을 의미하지 않습니다.</p>
<p><a href="experiments/cpp/dx11-wboit-benchmark/README.md">비교 방법과 측정 기록</a></p>
</td>
<td width="50%" valign="top">
<h3>04 / 게임 루프 실험</h3>
<a href="experiments/cpp/game-loop/update-order/README.md">
<img src="experiments/cpp/game-loop/update-order/reports/reference/2026-10-04/ui-hidden-lag.png" width="100%" alt="월드 좌표와 화면 좌표를 나란히 보여주며 무기와 카메라의 이전 프레임 참조를 확인하는 실험">
</a>
<p><strong>C++ / 시간 간격 / 갱신 순서 / 수명 / 충돌 / 로딩 / 재생</strong></p>
<p>여섯 실험에서 게임 루프의 선택에 따른 상태 차이와 비용을 비교합니다. 한국어 설명, 원본 코드 비교와 조건별 측정 결과를 함께 제공합니다.</p>
<p><a href="experiments/cpp/game-loop/README.md">여섯 실험 목록</a> / <a href="releases/game-loop/README.md">실행 패키지</a>. 각 측정의 조건과 한계는 실험별 기록에 구분합니다.</p>
<p><a href="experiments/cpp/game-loop/timestep/README.md">시간 간격과 보간</a> / <a href="experiments/cpp/game-loop/update-order/README.md">갱신 순서</a> / <a href="experiments/cpp/game-loop/object-lifecycle/README.md">객체 수명과 풀링 (한국어 비교 UI)</a> / <a href="experiments/cpp/game-loop/collision-broadphase/README.md">충돌 후보</a> / <a href="experiments/cpp/game-loop/resource-loading/README.md">리소스 로딩</a> / <a href="experiments/cpp/game-loop/input-replay/README.md">입력 재생</a></p>
</td>
</tr>
</table>

보스 AI의 현재 소스는 위 상대 경로로 연결합니다. [기존 공유 브랜치](https://github.com/Cocode96/Dev-Exploration-Lab/blob/feature/topdown-qlearning-arena/experiments/cpp/qlearning-boss-arena/README.md)는 이전 기록으로 유지합니다. 2026-10-12 통합과 패키지 검증은 로컬 결과이며 원격 push와 공개 릴리즈는 별개입니다.

## 모듈과 도구

실험에서 반복해서 사용하는 기능과 제작 과정의 도구를 정리합니다. 모듈의 독립 실행, 다른 프로그램에서의 재사용, 출시 게임 통합은 각각 확인한 범위로 기록합니다.

| 작업 | 제공하는 기능 | 현재 범위 |
|---|---|---|
| [Village Scene](docs/modules/village-scene/README.md) | DX11 마을 장면, 주민 애니메이션과 경로 이동, 카메라 경로, 색상/깊이/모션 출력 | 독립 데모와 DLSS 학습 전시관에서 사용. 출시 게임 통합은 미확인 |
| [Effect Tool](tools/effect-tool/README.md) | Point/Quad/Trail/Mesh 이펙트 편집, 프리셋과 로컬 이미지 탐색 | 별도 실행 도구. 빌드에는 기존 Mabinogi 엔진 체크아웃 필요 |
| [Binary Packer](tools/sb-packer/README.md) | 파일을 드롭해 이름, 크기와 원본 바이트를 `.sb` 컨테이너로 저장 | Windows 도구. 압축, 암호화와 복원 기능은 미포함 |
| [Python benchmark runner](tools/benchmark-runner/README.md) | 워밍업, 반복 실행과 CSV 기록 | 실험 측정에 사용하는 경량 도구 |

<details>
<summary><strong>Village Scene을 사용하는 학습 전시관 화면</strong></summary>

![기준 렌더, 저해상도, 교육용 시간 재구성과 모션 진단의 마을 비교](experiments/cpp/dlss-learning/Docs/village.png)

동일한 마을 장면을 기준 렌더, 저해상도 입력, 교육용 시간 재구성과 진단 화면에서 비교합니다. 마을의 소스와 에셋은 [원본 모듈](experiments/cpp/village-scene/README.md)에서 관리합니다.

</details>

## 학습과 실험

[학습 안내](docs/learning/README.md)에서 관심 있는 기능을 찾아 시작할 수 있습니다. 직접 구현하는 실습과 완성된 실험 코드는 각 프로젝트 문서에서 구분합니다.

| 주제 | 확인하는 내용 | 코드와 기록 |
|---|---|---|
| Unity 카메라 | FF7 리소스로 구도 계산과 전환을 분리한 추적, 락온과 캐릭터 교체 | [Camera Lab](experiments/unity/ff7-camera-lab/README.md) / [로컬 실행 패키지](releases/ff7-camera-lab/README.md) |
| 렌더러 구조 | DLL 교체 경계와 런타임 렌더러 구조 | [Q004](docs/questions/game-development/q004-runtime-renderer-dll-swap/README.md) / [실행 프로젝트](experiments/cpp/runtime-renderer-swap/README.md) |
| 병렬 처리 | 작은 Update 작업에서 CPU 단일 스레드, 작업 스레드와 Compute Shader의 비용 비교 | [Q005](docs/questions/game-development/q005-update-parallel-break-even/README.md) / [DX11 실험](experiments/cpp/dx11-update-break-even/README.md) |
| 머신러닝과 제작 설정 | 이펙트 메타데이터로 기존 WBOIT 설정 선택을 재현할 수 있는지, 데이터 분할에 따라 평가가 어떻게 달라지는지 | [기준 실험 코드](experiments/python/wboit-mode-recommender/README.md) / [질문과 토론](https://github.com/Cocode96/Dev-Exploration-Lab/discussions/19) |

WBOIT 추천 실험은 제작자의 기존 선택을 학습하는 기준 실험입니다. 렌더링 품질을 직접 판정하는 모델은 아니며, 유사 프리셋을 분리한 평가에서는 안정적인 추천 성능을 얻지 못했습니다.

## 작업과 기록 방식

```text
학습할 개념 / 필요한 기능 / 관찰한 문제
                  ↓
           실행 가능한 코드와 실습
                  ↓
        화면 관찰 / 측정 / 결과 검토
                  ↓
          재사용 모듈과 도구로 정리
                  ↓
       대상 게임에 연결하고 플레이 검증
```

실험의 조건과 원시 결과, 실패한 시도와 남은 의문도 보존합니다. 비교 결과는 해당 장면과 하드웨어, 데이터와 평가 조건 안에서 해석합니다. 현재 [통합 기록](docs/integrations/README.md)에는 학습 앱의 모듈 재사용을 연결했으며, 출시 게임 통합을 검증한 항목은 아직 없습니다.

문제와 목표, 플레이 관찰과 결과 검토를 바탕으로 작업 방향을 정하고, Codex를 코드 작성과 자동 검증에 활용합니다. 직접 구현하며 배우는 실습에서는 환경과 최소 뼈대를 준비하고 핵심 로직을 작성하는 흐름도 함께 사용합니다.

## 저장소 구조

```text
experiments/   실행 가능한 실험, 설정과 원시 측정 결과
  cpp/game-loop/  여섯 게임 루프 실험과 공통 UI
tools/         게임 개발과 반복 작업을 돕는 제작 도구
docs/
  learning/      개념 학습과 직접 실습의 시작점
  questions/     토론을 거쳐 정리한 기술 질문과 결론
  modules/       재사용 모듈의 사용법, 의존성과 검증 근거
  integrations/  소비 프로젝트의 연결과 플레이 검증 기록
releases/      버전과 빌드/패키징 스크립트
  windows/       그래픽스, 렌더러 DLL과 보스 AI 묶음
  game-loop/     여섯 게임 루프 실험 묶음
dist/          생성된 통합 패키지, Git 제외
```

[전체 실험과 통합 현황](experiments/README.md) / [개발 도구 목록](tools/README.md) / [학습 안내](docs/learning/README.md) / [모듈 목록](docs/modules/README.md) / [통합 기록](docs/integrations/README.md)

학습, 질문, 재사용과 적용 문서는 [문서 목록](docs/README.md)에 모읍니다. 실행 프로젝트별 빌드 안내와 측정 결과는 해당 프로젝트에 둡니다.

기존 실행 프로젝트의 경로는 유지하고, 학습과 모듈 안내에서 원본 소스로 연결합니다. 각 프로젝트의 README에 빌드 환경과 실행 방법을 둡니다. 측정 기록은 해당 실험의 `reports/reference/` 아래에서 조건과 함께 보존합니다. C++ 실행 프로그램은 주로 Windows를 대상으로 하며, 엔진과 SDK 의존성은 프로젝트마다 다릅니다.

실행 패키지의 선택, 제작과 실행은 [릴리즈 목록](releases/README.md)을 참고합니다.

## 질문과 협업

[Discussions](https://github.com/Cocode96/Dev-Exploration-Lab/discussions)에서는 구현 중의 의문, 실험 관찰과 설계 방향을 나눕니다. 재현 가능한 코드, 반례와 측정 결과를 함께 제안할 수 있습니다. 참여 시에는 [기여 가이드](CONTRIBUTING.md)를 참고해 주세요. 변경은 작업 브랜치 또는 fork에서 PR로 제안하며, `main` 직접 push와 force push는 허용하지 않습니다.

## English

Dev Exploration Lab is a workspace for learning, building and testing game technology, then organizing useful code into reusable modules and tools. It connects C++/DirectX game development with Python and AI through playable experiments, graphics tutorials, benchmarks and production tools.

The long-term goal is a conversational game creation system that turns an idea into a runnable, editable game by assembling verified modules, preparing resources and generating missing pieces. The overall system is still a concept. This repository contains individual experiments and tools that may form its foundation.

Current work includes a reinforcement-learning boss arena, a DLSS learning museum, a transparency benchmark, game-loop experiments, a reusable village scene and development tools. The museum uses an educational temporal reconstruction filter; actual DLSS SDK integration remains an unfinished exercise. Boss AI league training, frozen opponent pools and resume are integrated locally and verified with short runs. Long-run learning performance remains unvalidated.

Screenshots, source code and recorded measurements are linked above. Standalone verification, reuse in another application and integration into a release game are documented separately. Discussions support this work by collecting questions, observations and feedback.

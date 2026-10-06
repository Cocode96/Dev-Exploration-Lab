# DLSS 학습 게임

`0.8.0-museum`은 DX11/ImGui로 실행하는 그래픽스 튜토리얼이다. C++ 코드를 읽을 수 있지만 DLSS 입력과 화면 현상은 처음 연결해 보는 학습자를 기준으로, 장면 관찰에서 숫자와 엔진 코드로 이어지는 14강을 제공한다.

## 실행

```powershell
.\Run.ps1 -Configuration Release
```

실행 파일은 `x64/ReleaseMuseum/DlssMuseum-0.8.0-museum.exe`, 배포 ZIP은 `packages/DlssMuseum-0.8.0-museum.zip`이다. ZIP을 풀고 `START.cmd`를 실행한다. Windows, DX11 GPU와 x64 MSVC 런타임이 필요하다. 코드 컴파일에는 추가로 Visual Studio C++ 데스크톱 도구 v145와 Windows SDK가 필요하다. 강의와 마을 관찰에는 컴파일러나 NVIDIA SDK가 필요하지 않다.

## 강의 화면

기본 '함께 보기'는 강의 본문과 큰 관찰 영상 하나를 나란히 보여준다. '강의 집중'은 움직이는 장면을 숨기고, '장면 집중'은 관찰 화면만 보여준다. 목록은 선택해서 열며 좁은 창에서는 상단 강의 선택으로 이동한다. 본문 글자를 키우고 이전/다음 버튼은 설명 스크롤과 분리했다. 강의와 로그가 같은 도킹 탭을 공유하지 않는다. 각 강의는 `장면과 원리 → 숫자로 따라가기 → 조작과 관찰 → 연결해서 이해하기`의 네 단계다. 이전/다음으로 이동하거나 목록에서 바로 선택할 수 있다. 첫 강의부터 다시 열어도 기존 진행과 코드 초안은 보존된다. 타이틀의 `이어서 학습`은 마지막 강의/단계를 연다.

![강의와 마을 실습](Docs/tutorial.png)

| 번호 | 내용 |
|---|---|
| 00–02 | 전체 흐름, 샘플링과 앨리어싱, 쌍선형 보간 |
| 03–05 | 지터, 이력 혼합, 모션 벡터와 재투영 |
| 06–08 | 좌표와 깊이, 가림 해제와 이력 거부, HDR과 노출 |
| 09–11 | 엔진 한 프레임, SDK 수명과 오류 처리, 화질/성능 검증 |
| 12–13 | Ray Reconstruction과 DLAA, Frame Generation과 표시/입력 빈도 |

단계 완료 표시는 열람 기록이다. 이해도를 자동 판정하지 않는다. 노출, 거리, 프레임 비용과 FG 간격은 별도 숫자 모형으로 설명한다. RR, DLAA와 FG의 실제 GPU 실행은 포함하지 않는다.

## 실제 마을 관찰

Kenney CC0의 집 12채, 나무, 울타리와 화분을 배치하고 주민 16명이 길 그래프를 따라 이동한다. 주민은 서로 다른 출발 위치와 속도, 휴식 시계로 움직이며 대부분의 교차점을 곡선 경로로 계속 통과한다. 원본 FBX의 idle/run 뼈대 애니메이션을 스키닝한 정점 캐시를 보간해서 재생한다. 마을 코드와 에셋은 [독립 마을 모듈](../village-scene/README.md)에서 관리한다. 배포본의 에셋 출처는 `Assets/Village/SOURCES.md`에 포함된다.

마을 외곽은 코드로 생성한 낮은 폴리곤 산 능선으로 둘러쌌다. 카메라를 따라가는 스카이스피어와 같은 하늘색으로 수렴하는 거리 안개를 사용한다. 산은 깊이와 모션 렌더링에도 포함된다.

카메라는 Catmull-Rom 폐곡선으로 마을 전경, 주민 거리, 가림과 등장 경로를 이동한다. 무작위 카메라 대신 고정 경로를 사용해 관찰 조건을 재현한다. 강의 05부터 마을 화면을 자동으로 열며 언제든 단순 도형으로 돌아갈 수 있다.

![마을 비교](Docs/village.png)

- 기준 영상은 640 x 360으로 직접 렌더한다. 저해상도 입력은 160 x 90, 320 x 180, 640 x 360 중 선택한다.
- 기본 화면은 `볼 영상`으로 기준, 저해상도, 시간 재구성, 진단 중 하나를 선택한다. `나란히 비교`는 네 영상을 창 너비와 높이에 맞춰 보여준다.
- `일시정지`는 바로 사용할 수 있다. 카메라/주민 정지, 지터, 재투영, 깊이 거부와 이력 비중은 접힌 `실험 설정`에서 조작한다. 카메라 경로나 입력 크기 변경은 이력을 초기화한다.
- 모션은 현재와 이전 카메라, 주민의 월드 변환과 변형된 정점 위치로 만든다. 픽셀별 current-to-previous UV 차이이며 색상 매칭이 아니다. 모션 색은 출력 640 x 360의 픽셀/프레임 단위로 표시한다. 정지는 회색이며 방향은 색상, 크기는 채도로 표현한다. 색 포화 범위는 표시 감도만 바꾼다. 깊이는 가까울수록 검정이다.
- 이전 좌표가 화면 밖이거나 예상 이전 깊이와 저장한 깊이가 맞지 않으면 이력을 거부한다. 진단의 빨강은 거부한 픽셀이다. 첫 프레임과 하늘에도 표시될 수 있다.

마을은 실제 DX11 3D 장면이지만 **시간 재구성은 프로젝트의 단순 GPU 필터이며 실제 DLSS 출력이 아니다.** 학습된 모델, 고급 이력 클리핑, 그림자, 반사와 투명 표면 재구성은 없다. 주민끼리의 충돌 회피도 없다. 큰 이력 비중에서는 모형 자체의 흐림과 잔상이 나타날 수 있으며 이것을 DLSS 화질/성능으로 해석하지 않는다.

## 직접 작성하는 코드

02, 04, 05 강의의 `코드 실습 열기`에서 각각 `bilinear`, `blend_history`, `previous_x`의 빈 return을 작성한다. 힌트는 별도 버튼으로 열며 시작 코드에 정답을 채워 넣지 않았다. 저장 후 실제 C++ 컴파일러와 수치 검사를 실행한다. 기대값과 실제값, 컴파일 오류를 팝업에서 확인하고 실행 당시 단순 도형 입력에 함수를 적용한 결과도 볼 수 있다. 이 함수는 마을 셰이더에 주입되지 않는다.

![코드 실습과 오류 피드백](Docs/exercise.png)

초안은 `%LOCALAPPDATA%/DlssMuseum/exercises/room-N.cpp`, 진행은 `%LOCALAPPDATA%/DlssMuseum/tutorial-v1.txt`에 저장한다. 실행별 코드/입력/출력/로그는 `exercises/runs/`에 남긴다. 실행 도중 UI를 차단하지 않으며 검사 중단 버튼을 제공한다. 실행 제한은 5초, 컴파일 포함 전체 제한은 60초다. 자식 프로세스는 Windows Job으로 수명을 관리한다. 작성한 C++는 사용자 권한으로 실행하며 보안 샌드박스는 아니다.

## 단순 도형과 구조

기존 도형 모형은 CPU에서 128 x 72 샘플을 생성하고 DX11로 표시한다. 최근접/쌍선형, 두 장면의 서로 반대인 지터와 알려진 수평 이동을 비교한다. 이 모형은 실제 프레임 이력을 누적하지 않으며 화면 밖의 이력만 거부한다. 마을의 GPU 이력 누적과 구분한다.

기존 `MainApp → ApplicationContext → Renderer / DebugUiManager` 흐름과 클래스별 Visual Studio 필터를 사용한다. 공유 WBOIT 파일은 수정하지 않았다.

| 클래스/파일 | 역할 |
|---|---|
| `DlssMuseumPanel`, `DlssMuseumTutorial.cpp` | 타이틀, 강의 화면, 진행 저장, 실습 팝업 |
| `MuseumCourse` | 14개 한국어 강의와 관찰 절차 |
| `MuseumSimulation` | 단순 도형 모형과 실습 입력 |
| `ExerciseRunner` | 초안 저장, 비동기 컴파일/검사와 프로세스 정리 |
| `../village-scene/VillageScene`, `VillageSimulation`, `Village.hlsl` | 독립 마을 모듈, 주민 경로, 카메라, 하늘과 색상/모션/깊이 |
| `../village-scene/Tools/BakeVillage.cpp` | 원본 FBX를 재생 가능한 정점 캐시로 변환 |

## 검증과 패키징

```powershell
.\Run.ps1 -Configuration Debug -Verify
.\Run.ps1 -Configuration Release -Verify
.\Verify-Exercises.ps1
.\Package.ps1
```

2026-10-06, 0.6.0 기반 검증:

- Debug/Release 빌드와 288프레임 실행 검사: 타이틀, 안내, 14강 x 4단계, 마을 12개 설정, 코드 팝업, 복귀와 렌더러 크기 변경.
- GPU 읽기 검사: 마을 깊이와 모션이 유한하고 움직이는 표면이 존재한다. 카메라/주민/지터를 모두 정지한 뒤 모션이 0에 수렴하는 것도 확인한다. Catmull-Rom 경로의 폐곡선 연결과 유한값을 검사한다.
- 실습 통합 검사: 정답 3개, 잘못된 부호, 컴파일 오류, 실행 시간 초과, Job 중단과 초안 보존. 테스트용 사용자 폴더를 분리해 실제 초안을 덮어쓰지 않는다.
- 실제 GUI에서 강의 진입, 단계 이동과 저장, 모션 강의의 자동 마을 전환, 큰 비교 창, 코드 팝업, 컴파일 오류 표시와 저장/닫기를 확인했다.
- ZIP을 별도 폴더에 풀고 작업 디렉터리를 TEMP로 바꾼 실행에서도 같은 288프레임 검사를 통과했다. 원본/패키지 EXE의 SHA-256이 같고 로컬 초안, 실행 로그와 환경 파일이 포함되지 않음을 확인했다. 재실행 후 이어보기로 저장한 강의도 복원했다.
- 실제 DLSS Integration 경로는 핵심 빈 구간을 유지한다. 해당 파일의 원본 diff가 없음을 확인했으며 실제 DLSS 실행 성공을 주장하지 않는다.

이 PC에서 검증했으며 새 Windows 설치나 다른 GPU에서의 설치/실행 검증은 하지 않았다. 패키지는 에셋과 라이선스, 실습 템플릿/러너, 셰이더, README와 실행 파일을 포함한다. 소스용 원본 ZIP/변환 도구 실행 파일, 사용자 초안, 로그와 비밀정보는 넣지 않는다.

0.6.1 갱신 검증:

- 산 지형과 UX 변경 후 Debug/Release 288프레임 검사와 GPU 깊이/모션 검사를 통과했다.
- 실제 1282 x 752, 960 x 600 창에서 본문, 장면 집중, 네 영상 비교, 코드 팝업을 확인했다. 비교 창의 하단 영상과 닫기 버튼, 강의 이동 버튼과 코드 저장 버튼이 화면 안에 들어온다. 긴 본문/실행 보고서는 해당 영역에서 스크롤한다.
- 단순 도형 조작도 `도형 실험 설정`에서 열고 `볼 영상`으로 결과를 바꾼다. 관찰 절차의 안내 문구를 새 UI에 맞췄다.
- 0.6.1 ZIP을 별도 폴더에 풀어 TEMP 작업 디렉터리에서 288프레임 실행 검사를 통과했다. 패키지 EXE와 Release EXE의 SHA-256 일치, 로컬 진행/환경 파일과 실행 로그의 미포함을 확인했다.

0.7.0 갱신:

- 마을 구현과 에셋을 `../village-scene`으로 분리했다. `VillageScene.props`로 같은 코드를 소비하며 강의의 Renderer/ApplicationContext 의존성을 마을 모듈에서 제거했다.
- 거리 카메라의 수평 시선과 경로 속도를 수정했다. 스카이스피어, 산을 포함하는 원거리 평면과 방향별 안개색을 추가했다.
- 주민의 모델 정면과 이동 방향을 일치시키고 개인별 연속 경로/휴식 시계를 사용한다. 이동/휴식 인원과 삼각형 수는 화면에 표시하지 않는다.
- 모션 진단에 픽셀 단위 감도와 방향 범례를 추가했다. 원시 UV 벡터와 재투영 입력은 표시 감도와 독립적이다.
- Debug/Release 강의 288프레임 검사와 독립 소비자 360 GPU 프레임 검사를 수행했다. 120초 시뮬레이션의 경로 진행, heading, 프레임 이동량, 전원 동시 정지 없음과 이동/휴식 혼재를 검사했다.

0.8.0 강의 개정:

- 00장의 서비스/API 안내를 제거하고 입력/출력 해상도, 단순 확대의 정보 부족, 도형/마을/진단 화면의 차이와 전체 학습 순서를 설명한다.
- 14강 전체를 관찰 대상, 현상의 원인, 용어와 수치, 실제 UI 조작 순서로 보강했다. 샘플 위치, 함수의 입력/반환, CPU/GPU 역할, 픽셀/UV 단위를 풀어 설명한다.
- 05장은 방향 색과 표시 감도, 07장은 픽셀별 판정과 빨간 윤곽이 림라이트처럼 보이는 이유를 설명한다. 숫자 모형이 실제 마을을 바꾸는 조작과 구분되도록 했다.
- 모션 진단은 지터 성분을 제외한 이동을 기본으로 표시한다. `지터까지 색으로 보기`를 켜면 원래 벡터를 볼 수 있다. `진한 색 기준 (px/프레임)`을 낮출수록 작은 이동도 진해지며 재투영 입력이나 이동 속도는 바뀌지 않는다.
- 강의를 선택하면 해당 강의의 관찰 영상과 실험 설정으로 돌아간다. 05/06/07장은 각각 모션/깊이/이력 거부 화면을 열며, 진행 기록과 직접 작성한 코드는 유지한다.
- SDK 호출 지도에서 지원 조회/생성을 준비 단계, evaluate를 매 프레임 단계로 분리했다. 사용자 구현용 빈 함수는 채우지 않았다.

0.8.0 검증 (2026-10-06):

- Debug/Release 빌드와 288프레임 실행 검사를 통과했다. 14강 x 4단계, 12개 마을 설정, 크기 변경과 실습 창을 포함한다.
- 독립 마을 소비자 0.1.1의 Debug/Release 검사를 통과했다. 3개 입력 해상도, 0.1/8 px 감도에서 지터 제거 표시, 원시 벡터 보존과 시간 결과 안정성을 GPU 읽기로 확인했다.
- 1282 x 752 실행 창에서 00장 본문, 05장 감도/지터 포함 전환, 비교 창의 설명 펼치기와 닫기, 07장 예시/관찰 단계를 확인했다. 학습 진행 폴더를 분리해 사용자 진행을 덮어쓰지 않았다.
- 박물관 0.8.0과 마을 0.1.1 ZIP을 새 TEMP 폴더에 풀고 다른 작업 디렉터리에서 실행 검사를 통과했다. 원본/패키지 EXE와 셰이더의 SHA-256 일치, 로컬 진행/DB/빌드 중간 파일의 미포함을 확인했다. 사용자 진행 파일의 검토 전후 SHA-256도 동일했다.
- 실제 DLSS 함수와 C++ 실습 템플릿은 변경하지 않았다. 실제 DLSS 추론/성능과 다른 PC에서의 설치는 이번 검증 범위에 포함하지 않는다.

![00장 장면과 원리](Docs/course-overview.png)

![카메라 정지, 지터 제외 모션 진단](Docs/motion-without-jitter.png)

![같은 표시 감도에서 지터까지 포함한 모션 진단](Docs/motion-with-jitter.png)

위 두 모션 화면은 카메라 정지와 0.1 px/프레임 표시 기준에서 촬영했다. 주민은 계속 움직이므로 동일 프레임의 비교는 아니다. 지터 포함 화면에서는 정지 배경까지 강한 방향 색이 된다.

![07장 이력 거부와 빨간 윤곽 설명](Docs/history-rejection.png)

## 공식 자료

강의는 공개 원리와 엔진 통합 범위를 설명하며 NVIDIA 비공개 모델 내부 전체를 구현하거나 설명했다고 주장하지 않는다. SDK 호출명과 입력 계약은 선택한 버전의 문서를 확인한다.

- [NVIDIA DLSS 개요](https://developer.nvidia.com/rtx/dlss)
- [NGX DLSS Programming Guide](https://github.com/NVIDIA/DLSS/blob/main/doc/DLSS_Programming_Guide_Release.pdf)
- [Streamline SR 통합 가이드](https://github.com/NVIDIA-RTX/Streamline/blob/main/docs/ProgrammingGuideDLSS.md)
- [Streamline RR 통합 가이드](https://github.com/NVIDIA-RTX/Streamline/blob/main/docs/ProgrammingGuideDLSS_RR.md)
- [A Survey of Temporal Antialiasing Techniques 발표 자료](https://www.leiy.cc/publications/TAA/TAA_EG2020_Talk.pdf)
- [Unreal Engine Temporal Super Resolution 설명과 진단](https://dev.epicgames.com/documentation/en-us/unreal-engine/temporal-super-resolution-in-unreal-engine)

## 기존 SDK 실습 프레임워크

현재 소스 단계는 `0.3.0-source`다. 기존 WBOIT의 `Client::MainApp → Engine::ApplicationContext → Renderer / Manager` 구조를 따르고, 같은 `DebugUiManager`와 Dear ImGui를 재사용한다. 콘솔 진입점과 cout/cerr 출력은 사용하지 않는다.

프레임워크, 창, 렌더타겟과 ImGui는 Codex가 준비한다. 사용자는 실제 클래스와 함수 안의 DLSS 핵심 코드를 직접 작성한다. 핵심을 채우기 전에는 빌드가 실패해도 괜찮으며, 빌드 통과를 위한 임시 성공값이나 실습용 대체 함수는 넣지 않는다. 예제가 필요하면 대화에서 요청한다.

## 구조

| 코드 | 역할 |
|---|---|
| `Client/Private/Client.cpp` | Windows GUI 진입점 |
| `Client/MainApp` | 창, 메시지 루프, update/render 흐름 |
| `Client/DlssDebugPanel` | 입력/출력 텍스처와 DLSS 상태 표시 |
| `Engine/ApplicationContext` | Renderer와 Manager 조립 및 수명 관리 |
| `Engine/Renderer` | DX11 장치, 스왑 체인, 렌더타겟, 삼각형과 Present |
| `Engine/DlssManager` | NGX 초기화, DLSS 지원 조회, 기능 생성/실행/해제 |
| `../dx11-wboit-benchmark/Engine/DebugUiManager` | 기존 ImGui 작업창, 도킹, 로그 패널 재사용 |
| `Engine/Public/define_render.h` | 해상도, 창과 소스 버전 설정 |

위 클래스 경로는 역할을 나타낸다. 실제 파일은 기존 프로젝트처럼 각 영역의 Public/Private 폴더에 있고, Visual Studio 필터에서는 같은 클래스의 h/cpp를 함께 둔다. 기존 WBOIT 파일은 수정하지 않는다.

## 실제 실행 흐름

```text
wWinMain → MainApp → ApplicationContext 초기화
프레임: Renderer::render_input → DlssManager::render → ImGui 패널 → Renderer::present
종료: DLSS 해제 → ImGui 종료 → DX11 리소스 해제 → 창 정리
```

셰이더 컴파일과 NGX의 상태/오류는 ImGui 로그 패널에 표시한다. DX11 장치나 ImGui 자체를 생성하지 못해 화면을 띄울 수 없는 초기화 오류는 기존 Client와 같은 MessageBox로 알린다.

입력 색상은 640 x 360, 출력은 1280 x 720이다. 현재 삼각형 패스는 색상만 렌더링한다. DLSS 연결에는 깊이, 모션 벡터와 지터 입력 준비도 필요하며, 이 입력은 Renderer와 DlssManager의 실제 처리 구간에 연결한다.

## 직접 작성할 핵심

`Engine/Private/DlssManager.cpp`의 다음 함수에 핵심을 남겨 두었다.

- `query_support`: 지원 여부 조회
- `create_feature`: 입력 설정과 DLSS 기능 생성
- `evaluate`: 프레임별 DLSS 실행
- `release_feature`: DLSS 기능 핸들 해제

세 bool 함수의 `return /* 직접 작성 */;`는 빈 구간 표시다. 실제 구현으로 교체하기 전에는 C2561 컴파일 오류가 발생한다. `release_feature`의 본문도 작성해야 한다. 초기화, 호출 순서와 ImGui 로그 연결은 주변 코드에 준비되어 있다.

## 빌드와 현재 검증 범위

Visual Studio C++ 데스크톱 개발 도구, v145와 Windows SDK가 필요하다. `DlssLearning.sln`을 열어 Debug/Release x64로 빌드한다. 처음에는 SDK를 준비한다.

```powershell
.\Setup-Sdk.ps1
.\Run.ps1 -Experience Integration -BuildOnly
```

`Run.ps1 -Experience Integration`은 기존 실습 빌드 성공 후 GUI 프로그램을 실행한다. 빌드가 실패하면 기존 실행 파일을 실행하지 않는다. `-BuildOnly`는 빌드만 수행한다. 기본 실행 대상은 박물관이다.

2026-09-15 검증:

- Debug/Release x64에서 프레임워크 파일과 공유 ImGui 파일의 컴파일을 확인했다.
- 전체 빌드는 의도적으로 비운 DlssManager의 세 반환 구간에서 C2561 오류로 중단된다.
- 현재 소스의 링크, 실행과 새 ImGui 화면은 검증하지 않았다.
- 이전 버전에서 실행했던 6프레임 검사와 화면 캡처 결과를 현재 버전의 검증 결과로 사용하지 않는다.

SDK 실습 실행 파일/패키지는 갱신하지 않았다. `packages/DlssLearning-0.2.0-scaffold.zip`과 `Docs/render-targets.png`는 이전 구조의 결과다. 현재 `Package.ps1`은 실행 가능한 박물관 Release 빌드를 패키징하며, 빈 SDK 코드를 대신 구현하거나 임시 성공값을 넣지 않는다.

SDK, 빌드 결과와 패키지는 Git에서 제외한다. NVIDIA SDK는 공식 저장소의 고정 커밋에서 내려받고 SHA-256을 검사한다. 라이선스는 `external/DLSS/LICENSE.txt`에 있다.

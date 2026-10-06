# DLSS 박물관과 실습 프레임워크

`0.5.1-museum`은 기존 `MainApp → ApplicationContext → Renderer / DebugUiManager` 흐름에서 실행하는 DX11/ImGui 전시관이다. NVIDIA SDK 없이 실행하며, 같은 클래스의 h/cpp를 함께 배치하는 Visual Studio 필터와 기존 명명 방식을 유지한다. 도형의 샘플, 보간과 두 프레임 혼합은 CPU가 계산하고, DX11 텍스처 업로드와 화면 표시는 GPU가 수행한다.

## 박물관 실행

```powershell
.\Run.ps1 -Configuration Release
```

실행 파일은 `x64/ReleaseMuseum/DlssMuseum-0.5.1-museum.exe`다. 빌드에는 Visual Studio C++ 데스크톱 개발 도구, v145와 Windows SDK가 필요하다. 배포 파일 실행에는 Windows, DX11 GPU와 x64 MSVC 런타임이 필요하다. 이 PC 외의 GPU나 새 Windows 설치 환경은 검증하지 않았다.

실행하면 도킹 작업창 대신 게임 형태의 타이틀이 먼저 나타난다. 움직이는 픽셀 격자와 큰 제목을 배경으로 `전시 시작`, `관람 안내`, `종료`를 선택할 수 있다. 전시의 `타이틀로 돌아가기`는 재생을 멈추며, 다시 시작하면 첫 전시를 기본 조건으로 연다. 작은 창에서는 타이틀 메뉴 영역을 스크롤할 수 있다.

![DLSS 박물관 타이틀](Docs/title.png)

| 전시 | 비교와 조작 |
|---|---|
| 픽셀 확대실 | 높은 해상도에서 직접 샘플한 기준 영상, 최근접 확대, 쌍선형 확대를 비교한다. 입력 해상도, 중앙 확대와 장면 위치를 바꾼다. |
| 이전 프레임실 | 이전 영상과 두 프레임 혼합 결과를 추가한다. 지터, 이전 프레임 비중, 재투영을 전환한다. |
| 움직임과 잔상실 | 수평 이동량과 current-to-previous 화살표를 표시한다. 재생, 한 단계 이동과 잘못 정렬된 이력의 잔상을 비교한다. |

각 전시의 강의는 아래 `강의와 코드` 탭에 있다. 같은 위치의 `런타임 로그` 탭에서 초기화와 검증 결과를 확인한다. 전시를 바꾸거나 초기화하면 강의의 처음으로 돌아간다. 창의 도킹 경계를 드래그해 비교 화면과 설명 영역을 조절할 수 있다.

입력은 16 x 9, 32 x 18, 64 x 36이며 비교 영상은 모두 128 x 72다. 표시 단계에서는 point sampler를 사용해 최근접 결과에 추가 선형 필터가 적용되지 않게 한다. 기준 영상도 단일 위치 샘플이므로 완벽한 안티앨리어싱 정답 영상은 아니다.

이전 프레임은 현재 위치에서 이동량을 뺀 장면을 독립적으로 생성한다. 재생은 초당 30단계에 해당하는 속도로 현재 위치를 옮기며, 실제 렌더 루프의 이전 프레임을 계속 누적하지 않는다. 지터는 두 장면의 입력 샘플에 서로 반대인 `(0.25, -0.25)`와 `(-0.25, 0.25)` 오프셋을 적용한다. 출력 좌표에서 입력 샘플 위치로 변환할 때 이 오프셋을 보정한다.

장면 전체가 수평으로 이동하므로 current-to-previous 벡터는 `(-movement, 0)`이다. 모형은 이 알려진 이동량으로 이전 좌표를 계산하며 색상 매칭을 하지 않는다. 재투영을 끄면 동일 화면 좌표의 다른 표면을 혼합해 잔상을 관찰할 수 있다. 보간에 필요한 이전 입력 픽셀이 화면 밖에 있으면 현재 값만 사용한다.

**이 전시는 DLSS 내부 알고리즘이나 실제 DLSS 출력을 구현하지 않는다.** 두 프레임의 단순 혼합으로 시간 정보와 입력의 의미를 설명한다. 깊이 기반 가림 판정, 여러 프레임의 이력 누적, AI 추론과 성능 비교는 포함하지 않는다. 모든 조건에서 혼합 영상이 더 선명해진다는 의미도 아니다. DLSS Super Resolution이 저해상도 영상, 움직임 정보와 이전 프레임 정보를 활용한다는 설명은 [NVIDIA 공식 설명](https://developer.nvidia.com/rtx/dlss)에 연결한다.

## 전시 코드

| 클래스 | 역할 |
|---|---|
| `Client/DlssMuseumPanel` | 전시 이동, 조작, 강의와 모션 벡터 표시 |
| `Engine/MuseumSimulation` | 연속 도형 샘플, 최근접/쌍선형 보간, 지터와 이력 모형, 수치 검증 |
| `Engine/Renderer` | 기존 장치와 Present, 전시 이미지 텍스처와 표시 샘플러 |

`Museum=true` 빌드는 DLSS SDK 파일을 컴파일하거나 링크하지 않는다. 기존 Context의 Renderer와 DebugUiManager 조립 방식을 그대로 사용한다. `DlssManager.cpp`의 직접 작성 구간은 수정하지 않았다.

## 박물관 검증과 패키징

```powershell
.\Run.ps1 -Configuration Debug -Verify
.\Run.ps1 -Configuration Release -Verify
.\Package.ps1
```

`-Verify`는 창을 숨긴 상태에서 모형의 수치 검증, 타이틀, 관람 안내, 전시 시작과 복귀 상태 전환, 세 전시의 12개 설정, 60번의 이미지 업로드/ImGui/Present와 렌더러 크기 변경을 검사하고 종료한다. 결과는 실행 파일 옆의 `museum-verification.txt`에 저장한다. 이 검사는 실제 마우스 입력이나 새 PC의 설치를 검증하지 않는다.

2026-10-06 타이틀 검증 (`0.5.1-museum`):

- Debug/Release x64 빌드와 각각 60프레임 자동 실행 검사를 통과했다. 타이틀, 안내, 전시 진입과 복귀, 세 전시의 12개 설정과 렌더러 크기 변경을 검사한다.
- 실제 GUI에서 전시 시작, 관람 안내와 복귀, 전시에서 타이틀로 복귀, 종료 버튼을 클릭해 확인했다. 종료 후 해당 실행 프로세스가 없는 것을 확인했다.
- `Docs/title.png`는 실제 실행 화면이다. 제목용 글꼴은 ImGui atlas가 소유하며, 외부 배경 이미지나 별도 게임 엔진을 추가하지 않았다.
- ZIP을 별도 폴더에 풀고 TEMP를 작업 디렉터리로 사용한 실행에서도 60프레임 검사를 통과했다. 패키지의 EXE, README와 타이틀 캡처는 원본과 SHA-256이 일치했다. 같은 PC에서 검증했다.

2026-10-06 기존 전시 검증 (`0.4.0-museum`):

- Museum Debug/Release x64 빌드와 각각 48프레임 자동 실행 검사를 통과했다.
- 쌍선형 중앙값, 최근접 선택과 경계 clamp, 정지 이력, 비중 0, 재투영 방향, 정렬 해제 시 변화, 출력 크기와 값 범위를 검사했다. 16/32/64 입력 폭과 양/음 이동의 내부 영역도 비교했다.
- 실제 GUI에서 첫 전시의 세 영상과 이전 프레임실로의 마우스 전환을 확인했다. 움직임실과 재생 설정은 자동 렌더 검사로 확인했다.
- Integration Release 빌드는 원래 비어 있던 `DlssManager`의 세 반환 구간에서 C2561로 중단됐다. 실제 DLSS 실행 성공으로 보고하지 않는다.
- ZIP을 별도 폴더에 풀고 작업 디렉터리를 TEMP로 바꾸어 패키지 EXE의 동일한 48프레임 검사를 통과했다. 소스 빌드 EXE와 압축 해제 EXE의 SHA-256이 일치했다. 이는 같은 PC에서의 압축 해제 검증이다.

패키지는 `packages/DlssMuseum-0.5.1-museum.zip`이며 EXE, ImGui 라이선스, README와 `START.cmd`를 포함한다. DLL이나 NVIDIA 모델을 배포하지 않는다. SDK, 실행 파일, 로컬 검증 보고서와 패키지는 Git에서 제외한다.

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

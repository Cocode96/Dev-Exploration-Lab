# DLSS 프레임워크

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
.\Run.ps1 -BuildOnly
```

`Run.ps1`은 빌드 성공 후 GUI 프로그램을 실행한다. 빌드가 실패하면 기존 실행 파일을 실행하지 않는다. `-BuildOnly`는 빌드만 수행한다.

2026-09-15 검증:

- Debug/Release x64에서 프레임워크 파일과 공유 ImGui 파일의 컴파일을 확인했다.
- 전체 빌드는 의도적으로 비운 DlssManager의 세 반환 구간에서 C2561 오류로 중단된다.
- 현재 소스의 링크, 실행과 새 ImGui 화면은 검증하지 않았다.
- 이전 버전에서 실행했던 6프레임 검사와 화면 캡처 결과를 현재 버전의 검증 결과로 사용하지 않는다.

현재 실행 파일/패키지는 갱신하지 않았다. `packages/DlssLearning-0.2.0-scaffold.zip`과 `Docs/render-targets.png`는 이전 구조의 결과다. `Package.ps1`은 Release 빌드가 성공해야 패키징을 진행하므로 현재 빈 코드 상태에서는 새 패키지를 생성하지 않는다.

SDK, 빌드 결과와 패키지는 Git에서 제외한다. NVIDIA SDK는 공식 저장소의 고정 커밋에서 내려받고 SHA-256을 검사한다. 라이선스는 `external/DLSS/LICENSE.txt`에 있다.

# DLSS 렌더타겟 뷰어

`0.2.0-scaffold`는 DX11에서 만든 입력/출력 텍스처를 ImGui에 나란히 표시한다. 왼쪽은 실제로 삼각형을 렌더링한 640 x 360 입력이고, 오른쪽은 배경색으로 초기화한 1280 x 720 출력이다. DLSS 핵심 코드는 사용자가 실제 실행 위치에서 작성할 수 있도록 남겨 두었다.

![입력 삼각형과 연결 전 출력 텍스처](Docs/render-targets.png)

## 실행

Visual Studio의 C++ 데스크톱 개발 도구와 v145 도구 집합을 사용한다. `DlssLearning.sln`을 열어 x64로 빌드한 뒤 Ctrl+F5로 실행한다. 창의 닫기 버튼으로 종료한다.

새 환경에서는 이 폴더의 PowerShell에서 SDK를 먼저 준비한다.

```powershell
.\Setup-Sdk.ps1
.\Run.ps1
```

Release 실행은 `Run.ps1 -Configuration Release`를 사용한다. Dear ImGui 1.91.8은 같은 저장소의 `../dx11-wboit-benchmark/ThirdParty/imgui`를 참조한다. 원본 라이브러리 파일은 변경하지 않는다. NVIDIA SDK는 공식 저장소의 고정 커밋에서 내려받고 SHA-256을 검사한다.

## 렌더링 흐름

```text
DX11 입력 렌더링 → [DLSS 처리 TODO] → ImGui::Image → 백버퍼 → Present
```

- `RenderTargetViewer`가 텍스처와 RTV, SRV를 만든다. RTV는 렌더링 결과를 쓰는 뷰이고, SRV는 ImGui 셰이더가 텍스처를 읽는 뷰다.
- `Scene.hlsl`이 입력 렌더타겟에 삼각형을 그린다.
- DLSS Super Resolution은 엔진이 제공한 저해상도 화면과 추가 정보를 이용해 고해상도 영상을 재구성하고, 엔진이 준비한 출력 텍스처에 기록한다.
- ImGui는 SRV로 두 텍스처를 표시한다. ImGui의 표시 크기를 늘리는 것만으로 DLSS가 적용되지는 않는다.

입력과 출력의 실제 해상도는 `define_render.h`에 있다. 창 크기를 바꾸면 백버퍼와 미리보기 배치가 바뀌고 두 텍스처의 해상도는 유지된다.

## 직접 작성할 위치와 현재 한계

`main.cpp`의 초기화 구간에는 지원 여부 조회와 DLSS 기능 생성 자리가 있고, 렌더링 루프에는 `viewer.render_input()` 다음에 DLSS 실행 자리가 있다. 종료 구간에는 기능 핸들 해제 자리가 있다. 별도의 실습 파일로 분리하지 않는다. 예제와 설명은 요청할 때 확인한다.

현재 DLSS는 실행하지 않는다. 오른쪽은 텍스처의 초기화 상태이며, 업스케일링 결과가 아니다. 실제 연결에는 깊이, 모션 벡터, 카메라 지터 등 입력 준비와 DLSS 기능 생성/실행이 필요하다. 현재 삼각형 패스는 색상만 출력한다.

## 검증

2026-09-15, RTX 5060 Laptop GPU:

- Debug x64 / Release x64 빌드와 실행 성공
- DX11 장치 생성, NGX 초기화, 기능 정보 획득 성공
- 구성별 6프레임 렌더링, 중간 창 크기 변경, 백버퍼 BMP 캡처 성공
- DX11 디버그 메시지 검사에서 warning/error/corruption 없음
- 캡처에서 입력 삼각형, 빈 출력 텍스처, 해상도와 미연결 표시 확인

자동 검증은 `Run.ps1 -SmokeTest`로 실행한다. 창을 숨긴 상태에서 렌더링하고, 크기를 변경한 후 `x64/<구성>/render-targets.bmp`에 캡처하고 종료한다. 이 검증 모드는 Windows Graphics Tools의 DX11 디버그 레이어가 필요하다. 일반 실행은 디버그 레이어를 요구하지 않는다.

## 로컬 패키지

`Package.ps1`은 Release 빌드와 자동 검증 후 `packages/DlssLearning-0.2.0-scaffold.zip`을 만든다. 실행 파일, 셰이더, DLSS DLL, 라이선스, 문서와 `START.cmd`를 포함한다. 실행 대상 PC에는 NVIDIA GPU/드라이버와 Visual C++ x64 런타임이 필요하다.

SDK 원본, 빌드 결과, 로그와 로컬 패키지는 Git에서 제외한다. SDK 이용 조건은 `external/DLSS/LICENSE.txt`에 있다. 원격 릴리즈는 게시하지 않았다.

## 공식 자료

- [NVIDIA DLSS](https://developer.nvidia.com/rtx/dlss)
- [사용한 NVIDIA DLSS SDK 커밋](https://github.com/NVIDIA/DLSS/tree/374959484e79a640feaba44c93ac8cfb0a03f5b5)
- [DLSS 통합과 입력 버퍼](https://developer.nvidia.com/blog/how-to-integrate-nvidia-dlss-4-into-your-game-with-nvidia-streamline/)

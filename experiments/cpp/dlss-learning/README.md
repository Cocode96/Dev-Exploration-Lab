# DLSS 직접 구현 실습

현재 단계는 `0.1.1-scaffold`다. DX11 장치 생성, NGX 초기화와 기능 정보 획득까지 준비되어 있다. `main.cpp`의 실제 실행 흐름에서 DLSS 지원 여부 조회 호출만 `TODO`로 남겨 두었다. 아직 화면 렌더링이나 DLSS 업스케일링을 수행하지 않는다.

## 실행

Visual Studio의 C++ 데스크톱 개발 도구와 v145 도구 집합을 사용한다. `DlssLearning.sln`을 열어 x64로 빌드한 뒤 Ctrl+F5로 실행한다.

새 환경에서는 이 폴더의 PowerShell에서 SDK를 먼저 준비한다.

```powershell
.\Setup-Sdk.ps1
.\Run.ps1
```

Release 빌드와 실행은 `Run.ps1 -Configuration Release`를 사용한다. SDK는 NVIDIA 공식 저장소의 고정 커밋에서 내려받고 SHA-256을 검사한다. SDK 원본과 실행 파일, 로그는 Git에서 제외한다. SDK 이용 조건은 `external/DLSS/LICENSE.txt`에 있다.

`Package.ps1`은 Release 빌드와 실행 확인 후 `packages/DlssLearning-0.1.1-scaffold.zip`을 만든다. 이는 현재 실습 시작 상태의 로컬 실행 패키지이며, DLSS 기능 완성본이 아니다. 패키지의 `START.cmd`로 실행할 수 있다. 코드 수정은 원본 프로젝트에서 한다. 다른 PC에서는 Visual C++ x64 런타임이 필요할 수 있다.

2026-09-15 검증: RTX 5060 Laptop GPU에서 Debug x64와 Release x64 빌드 및 실행이 성공했다. 두 구성 모두 NGX 초기화와 기능 정보 획득 후 `TODO`를 출력했다. 사용자가 작성할 지원 조회와 실제 업스케일링은 아직 검증하지 않았다.

## 작성 위치

`main.cpp`에서 `NVSDK_NGX_D3D11_GetCapabilityParameters`가 성공한 분기의 `TODO`를 작성한다. 주변 초기화, 결과 출력과 정리 코드는 그대로 이어진다. 필요한 예제와 설명은 요청할 때 함께 확인한다.

```text
NVIDIA GPU 선택 → DX11 장치 생성 → NGX 초기화
→ 기능 정보 획득 → [지원 여부 조회 TODO] → 결과 출력 → 정리
```

GPU 이름만으로 실행 가능 여부를 확정하지 않는다. 장치와 드라이버, SDK를 연결한 상태에서 기능 정보를 읽는다. 지원 조회 성공은 실제 업스케일링 검증과도 별개다.

## 시작 상태의 예상 출력

아래는 SDK 초기화와 기능 정보 획득이 성공한 환경의 출력 형태다. GPU 이름은 실행 환경에 따라 달라진다.

```text
DLSS Learning 0.1.1-scaffold
GPU: <선택한 NVIDIA GPU>
DX11 device: OK
NGX initialization: OK
Capability parameters: OK
TODO: query DLSS availability here in main.cpp.
```

`TODO`는 작성할 자리를 남긴 정상적인 시작 상태다. 작성 후에는 마지막 줄이 `DLSS Super Resolution: available` 또는 `unavailable`로 바뀐다. 조회 오류가 발생하면 16진수 오류 코드가 출력된다.

## 공식 자료

- [DLSS 설명](https://developer.nvidia.com/rtx/dlss)
- [사용한 NVIDIA DLSS SDK 커밋](https://github.com/NVIDIA/DLSS/tree/374959484e79a640feaba44c93ac8cfb0a03f5b5)
- [NGX 초기화와 capability API](https://github.com/NVIDIA/DLSS/blob/374959484e79a640feaba44c93ac8cfb0a03f5b5/include/nvsdk_ngx.h)
- [파라미터 조회 인터페이스](https://github.com/NVIDIA/DLSS/blob/374959484e79a640feaba44c93ac8cfb0a03f5b5/include/nvsdk_ngx_params.h)

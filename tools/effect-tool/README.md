# Effect Tool 0.2.1

Dev Exploration Lab의 독립 실행 이펙트 편집기다. 마비노기에서 분리한 Point, Quad, Trail, Mesh, 프리셋 편집 코드를 `tools/effect-tool`에서 관리한다. 게임 레벨을 로딩하지 않는다.

## 빌드와 실행

Windows, Visual Studio C++ v143, Windows SDK가 필요하다. 렌더링은 기존 마비노기 엔진을 사용하므로 로컬 `Mabinogi-Project` 체크아웃도 필요하다. 엔진의 `EFFECT_TOOL` 지원이 포함된 `847b7af8` 이후 호환 버전을 사용한다. 엔진과 ImGui를 해당 체크아웃에서 빌드하며, 이펙트 편집기와 미리보기 클래스, 셰이더 소스는 이 폴더가 소유한다. 이전 `Mabinogi-Project/EffectTool` 폴더에는 의존하지 않는다.

Dev Exploration Lab 루트에서 실행한다.

```powershell
./tools/effect-tool/Build.ps1 -MabinogiRoot 'D:/Projects/Mabinogi-Project'
./tools/effect-tool/Run.ps1
./tools/effect-tool/Build.ps1 -Package
```

처음 전달한 경로는 Git에서 제외한 `Default/Mabinogi.local.props`에 저장한다. 이후에는 경로 인자를 생략할 수 있다. `MABINOGI_ROOT` 환경 변수로도 지정할 수 있다. Visual Studio에서는 최초 빌드 후 `Default/EffectTool.vcxproj`를 연다.

- 실행 파일: `Bin/EffectTool.exe`
- 로컬 패키지: `dist/EffectTool-v0.2.1-win64.zip`
- 패키지 실행 파일: 압축을 푼 폴더의 `Bin/EffectTool.exe`

엔진 산출물과 중간 파일도 이 도구의 `Bin`, `build`에 생성한다. 마비노기 게임용 Engine DLL과 SDK를 덮어쓰지 않는다. 실행 파일이 자신의 위치를 기준으로 작업 폴더를 잡으므로 탐색기나 다른 작업 디렉터리에서도 실행할 수 있다.

## 이미지와 로컬 데이터

마비노기의 `Client/Bin/Resources/Textures/EffectTexture`를 직접 읽는다. 전체 이미지 라이브러리를 이 저장소로 복사하지 않는다. 연결 경로는 `Bin/image-source.json`에 저장한다.

이미지와 텍스처 확장자는 대소문자 모두 `.gitignore`로 제외한다. `Bin`, `build`, `dist`, 로컬 경로 설정도 제외한다. 스크린샷을 포함한 이미지 파일은 커밋하지 않는다. 변환 완료 모델과 기본 실행 텍스처, 프리셋은 빌드할 때 로컬 `Bin`에 준비하며, 기존 프리셋 편집 내용은 보존한다.

탐색기에서 DDS, PNG, JPEG, BMP, TIFF 파일을 드롭하면 `Bin/Resources/Textures/EffectTexture/Imported`에 복사한다. 이름이 겹치면 새 이름을 만들며 원본은 변경하지 않는다. 폴더를 드롭하면 해당 폴더를 연다. 카탈로그는 같은 폴더의 `catalog.json`이다.

배포 패키지에는 전체 프로젝트 이미지, 가져온 이미지와 카탈로그, 개인 이미지 경로를 넣지 않는다. 기본 실행 텍스처와 변환 완료 모델의 재질 이미지는 로컬 패키지에 포함한다. 다른 PC에서는 `Images > Open folder`로 이미지 라이브러리를 연결한다. 프로젝트 텍스처를 참조하는 프리셋은 원본 이미지가 있어야 동일하게 표시된다.

## 화면과 사용 흐름

Graphite Mint 테마를 사용한다. 왼쪽 위는 미리보기, 오른쪽은 속성과 프리셋, 왼쪽 아래는 이미지다. `Workspace > Reset layout`으로 기본 배치를 복원한다.

1. 상단 `Editor`에서 Point, Quad, Trail, Mesh 또는 프리셋 패키지를 선택한다.
2. 이미지 창 위의 경로 메뉴에서 폴더를 선택한다. 그리드에는 현재 폴더의 이미지 파일만 표시한다.
3. 이미지를 더블클릭하거나 속성의 텍스처 영역에 드래그한다. Mesh는 선택한 메시와 텍스처 슬롯에 적용한다.
4. 속성의 `Emission`, `Movement`, `Color and size`, `Material and transparency`, `Texture and sprite UV`를 펼쳐 수정한다.
5. `Replay`로 재생하고 `Presets > Save New Preset`으로 저장한다.

`Images` 메뉴에서 프로젝트 이미지, 가져온 이미지, 다른 폴더를 선택한다. 경로 옆 `...` 메뉴는 폴더 생성과 탐색기 열기, `Size`는 썸네일 크기 조절이다.

`Space`는 재생, 미리보기 위에서 `Tab`은 카메라 조작 전환, `WASD`는 이동이다. 속성을 편집할 때에는 카메라 입력을 받지 않는다.

## 코드 구조

| 클래스 | 역할 |
| --- | --- |
| `CEffect_Tool` | 편집 대상 전환, Point/Quad/Trail 속성과 프리셋 패키지 |
| `CEffectMeshEditor` | 메시, 텍스처 슬롯, UV와 트랜스폼 키프레임 |
| `CEffectPresetSerializer` | 기존 프리셋 JSON 읽기와 쓰기 |
| `CEffectImageLibrary` | 폴더 탐색, 썸네일, 이미지 가져오기와 드래그 |
| `CEffectToolApp` | 독립 실행 초기화와 엔진 프레임 |
| `CEffectToolLayout` | 테마, 도킹과 미리보기 |

`Public`, `Private`, `Initialize/Update/Render`, 기존 `shared_ptr` 사용 방식과 프리셋 구조를 유지한다. Visual Studio 필터는 클래스별로 헤더와 소스를 함께 둔다.

`ThirdParty/json`은 nlohmann/json 3.12.0 단일 헤더다. [원본 MIT 라이선스](https://github.com/nlohmann/json/blob/v3.12.0/LICENSE.MIT)를 함께 보관한다.

## 검증

```powershell
./tools/effect-tool/Run.ps1 -SmokeTest
./tools/effect-tool/Tests/Verify-Images.ps1
./tools/effect-tool/Tests/Verify-GitIgnore.ps1
```

이미지 검증은 임시 실행 환경에서 한글과 `%` 경로, 중복 이름, 잘못된 이미지, 지원하지 않는 파일, 원본 보존, 재시작, 가져온 이미지 재사용, 손상된 카탈로그 보존을 검사한다. 네 차례 각각 120프레임 실행한다. `--import`는 네이티브 드롭과 같은 함수를 호출하며 탐색기 드래그 자체를 자동화하지는 않는다. Git 검증은 36개 확장자 표기와 인덱스를 검사한다.

2026-09-18 검증 결과: 새 경로에서 Engine/Effect Tool Release 빌드와 셰이더 컴파일, 이미지 검증 4회, 실행 파일과 패키지의 120프레임 정상 종료가 통과했다. 한글과 공백이 포함된 다른 폴더에 ZIP을 풀어 실행했고 EXE/DLL 해시가 빌드 산출물과 일치했다. 기존 프리셋 792개도 바이트 단위로 보존했다. UI 입력 라벨과 직렬화, 미리보기 구현은 이전 코드와 대조했다.

## 범위

새 FBX 변환은 마비노기의 FBX Converter에서 수행한다. 네이티브 드롭 대상은 이미지와 이미지 폴더다. 게임 캐릭터 애니메이션과 게임 레벨 재생은 포함하지 않는다. Trail 프리셋 저장 UI는 기존 코드처럼 비어 있다.

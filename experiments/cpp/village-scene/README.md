# Village Scene

`0.2.0`은 Kenney 마을, 애니메이션 주민, 카메라 경로와 스카이스피어를 그리는 C++20/DX11 소스 모듈이다. DLSS, NGX, 강의 UI, 특정 프로젝트의 Renderer/ApplicationContext에 의존하지 않는다. DLSS 학습 게임과 이 폴더의 독립 데모가 같은 모듈을 사용한다.

## 실행

```powershell
./Run.ps1 -Configuration Release
./Run.ps1 -Configuration Release -Verify
./Run.ps1 -Configuration Debug -Verify
./Package.ps1
```

빌드는 Visual Studio C++ v145와 Windows SDK를 사용한다. 데모 UI만 저장소의 `../dx11-wboit-benchmark/ThirdParty/imgui`를 사용하며 모듈 본체는 ImGui에 의존하지 않는다. 실행 파일은 `x64/Release/VillageDemo-0.2.0.exe`, 실행용 패키지는 `packages/VillageScene-0.2.0.zip`이다. 패키지는 Windows/DX11에서 `START.cmd`로 실행한다. 정적 CRT를 사용하며 실행 시 네트워크나 에셋 다운로드가 필요 없다.

## 다른 프로젝트에서 사용

소스 저장소에서 `Public`, `Private`, `Assets`, `Village.hlsl`, `VillageScene.props`를 함께 참조한다. VS 프로젝트의 C++ 속성 뒤, `Microsoft.Cpp.targets` 앞에서 다음을 가져온다. 실행 ZIP은 런타임 배포본이며 소스 모듈은 저장소에 있다.

```xml
<Import Project="..\village-scene\VillageScene.props" />
```

props는 소스, 헤더, DX11/WIC 라이브러리와 에셋 복사를 연결한다. C++20, x64와 `NOMINMAX`는 소비 프로젝트에서 설정한다.

```cpp
Village::VillageScene scene;
Village::VillageScene::Settings settings;
// executable_directory contains Assets/Village and Village.hlsl.
if (!scene.initialize(device, executable_directory)) { /* inspect scene.error() */ }
if (!scene.render(device, immediate_context, settings, delta_seconds)) { /* handle failure */ }
ID3D11ShaderResourceView* color = scene.view(0);
ID3D11ShaderResourceView* motion_depth = scene.motion_depth();
```

호출자는 장치와 immediate context의 수명을 유지한다. 모듈은 자체 GPU 리소스를 `ComPtr`로 소유하며 장치/context를 저장하거나 파괴하지 않는다. 초기화는 인스턴스당 한 번, 렌더 호출은 같은 장치/context에서 순차 실행한다. 렌더 함수는 DX11 파이프라인 상태를 바꾸므로 호출 뒤 소비자의 렌더타깃과 필요한 상태를 다시 바인딩한다. 반환 SRV는 빌린 포인터이며 다음 렌더에서 내용이 바뀐다. 입력 크기 변경 시 motion/depth SRV가 재생성되므로 매번 다시 조회한다.

- `view(0)`: 640 x 360 기준 렌더
- `view(1)`: 현재 입력을 640 x 360으로 확대
- `view(2)`: 선택 가능한 교육용 시간 필터 결과
- `view(3)`: 깊이/모션/이력 거부 진단
- `motion_depth()`: 입력 해상도의 RGBA32F. RG는 current-to-previous UV 차이, B는 예상 이전 선형 깊이, A는 현재 선형 깊이. 하늘의 깊이 표식은 1000이다.

시간 필터는 일반적인 재투영/깊이 검사 예시이며 DLSS 추론이 아니다. 다른 렌더링 실험은 기준 영상과 원시 motion/depth를 바로 사용할 수 있다. 주민/카메라 경로만 필요하면 DX11 없는 `VillageSimulation`을 사용한다. `update()`가 주민 상태를 갱신하고 `actors()`가 읽기 전용 상태를 반환한다.

## 장면과 움직임

외곽 산은 카메라 경로 바깥의 연속 지형이다. 카메라를 따라가는 반경 500 스카이스피어에 방향별 하늘색과 태양을 그린다. 지형 안개도 같은 방향의 하늘색을 사용한다. 원거리 평면은 1200으로 산과 스카이스피어를 포함한다. 하늘 모션은 카메라 평행 이동을 제거하고 회전을 반영한다.

카메라는 세 개의 Catmull-Rom 폐곡선이다. 호 길이 표로 경로를 재매개화해 짧은 회전 구간과 긴 직선의 속도 차이를 줄였다. 거리 카메라는 중앙 화단을 피한 차선에서 시작해 수평 전방을 바라본다. 지면 가까운 점으로 시선을 낮추지 않는다.

주민은 도로 그래프에서 되돌아가기를 피하며 다음 목적지를 고른다. 짧은 Hermite 접선으로 교차점을 부드럽게 통과한다. 주민마다 출발 위치, 차선 편차, 속도, 애니메이션 위상과 휴식 시계를 다르게 초기화한다. 대부분의 교차점은 멈추지 않고 통과하며, 휴식은 개인 타이머가 만료된 뒤 도착한 교차점에서 발생한다. 경로는 고정 시드로 재현 가능하다. 충돌/군중 회피는 구현하지 않았다. 화면에는 이동/휴식 인원과 삼각형 수를 표시하지 않는다.

Kenney 변환 정점의 정면은 -Z다. 진행 방향은 +Z 기준 `atan2(dx,dz)`로 계산하므로 렌더 회전에 PI를 더해 얼굴과 이동 방향을 일치시킨다. 걷는 방향을 뒤집기 위해 모션 벡터 부호를 바꾸지는 않는다.

## 모션 색 읽기

0 UV 이동은 회색이다. 진단은 UV에 `(640,360)`을 곱해 출력 픽셀/프레임으로 바꾼 뒤 방향은 색상, 크기는 채도로 표시한다. `진한 색 기준 (px/프레임)`은 그 이동 크기 이상에서 최대 채도가 되는 기준이다. 숫자가 낮을수록 작은 이동도 진해진다. 원시 벡터나 시간 필터 입력은 바꾸지 않는다.

빨강은 오른쪽, 연두는 위, 청록은 왼쪽, 보라는 아래의 **이전 위치 방향**이다. 화면에서 오른쪽으로 움직이는 사람의 재투영 벡터는 왼쪽이다. 카메라를 정지하면 건물과 지형은 거의 회색이고 움직이는 주민만 색을 띤다.

0.1.1부터 기본 진단은 이전/현재 지터의 UV 차이를 빼고 표시한다. 지터는 프레임마다 방향이 바뀌므로 이를 이동과 함께 표시하면 정지 표면도 번갈아 진한 색이 될 수 있었다. `Settings::motion_include_jitter` 또는 UI의 `지터까지 색으로 보기`를 켜면 원래 벡터를 표시한다. 지터를 제거하는 것은 진단 계산뿐이다. `motion_depth()`와 시간 필터는 지터를 포함한 원래 벡터를 유지한다. 0.001 출력 픽셀 미만의 진단 이동은 부동소수점 오차의 방향 색을 확대하지 않도록 회색으로 표시한다.

GPU 회귀 검사는 160/320/640 입력 폭에서 정지 장면과 교대 지터를 렌더링한다. 0.1/8 px 표시 기준에서 보정된 진단이 회색인지, 원시 모션에 0.5 입력 픽셀의 교대 이동이 남는지, 지터 포함 진단에 색이 나타나는지 확인한다. 고정된 장면에서 표시 설정을 바꿔도 원시 모션이 동일하고 시간 결과의 차이가 0.0001 이하인지 검사한다.

## 검증

`--verify`는 120초 분량의 16명 이동을 60Hz로 검사한다. 이동 방향과 heading 일치, 프레임 간 이동 상한, 유한값과 위치 범위, 전원 동시 정지 없음, 이동/휴식 상태 혼재, 각 주민의 경로 진행과 휴식을 확인한다. 카메라는 폐곡선 연결과 수평 시선, 유한값을 검사한다.

독립 데모는 360 GPU 프레임 동안 세 카메라와 세 해상도를 실행한다. GPU 읽기로 유한 깊이/모션, 전부 정지했을 때 0 모션, 카메라만 정지했을 때 정적 픽셀과 주민 이동 픽셀의 공존을 검사한다. DLSS 소비자는 기존 288프레임 강의/렌더링 검사를 별도로 수행한다.

2026-10-06, 0.1.1의 Debug/Release 검사와 DLSS 소비자 0.8.0의 Debug/Release 검사를 통과했다. ZIP을 별도 TEMP 폴더에 풀고 다른 작업 디렉터리에서 360프레임 검사와 지터 진단 회귀 검사를 통과했다. 배포 EXE/셰이더는 빌드 산출물과 SHA-256이 같으며 로컬 진행/DB/빌드 중간 파일을 포함하지 않는다.

에셋은 [Kenney CC0 원본과 변환 기록](Assets/Village/SOURCES.md)을 따른다. 원본 변환 도구와 다운로드 스크립트도 이 모듈 폴더로 옮겼다. 단순 조명과 시간 필터를 사용하며 실제 DLSS, 그림자, 반사, 충돌 회피를 제공하지 않는다.


## 0.2.0 같은 장면의 지터 비교 API

`Settings::jitter_comparison`은 기본 false다. true이면 시뮬레이션을 한 번 갱신한 뒤 같은 카메라/주민/입력 크기로 지터를 끈 영상을 추가 렌더한다. 비교용 렌더와 텍스처 비용은 이 설정을 켰을 때만 발생한다.

- `view(4)`: 지터를 끈 입력의 640 x 360 쌍선형 확대. 최근 성공한 render가 비교 모드일 때만 유효하며 비교를 끄거나 렌더가 실패하면 nullptr이다. 기존 view(0~3)의 의미는 유지한다.
- `jitter_uv()`: 최근 투영 지터의 UV 오프셋. 입력 폭/높이를 곱하면 입력 픽셀 단위다.
- `analyze_jitter(device, context)`: 전체 비교 영상의 GPU readback. `valid` 확인 후 사용한다. `reference_difference[0/1/2]`는 지터 끔/현재/누적과 기준 영상의 RGB 평균 절대 차이, `sampling_difference`는 지터 끔과 현재의 차이다. 채널 값 0~1 스케일이며 크롭/확대 표시와 무관하다. 동기 읽기 비용이 있으므로 사용자가 분석할 때만 호출한다.

```cpp
settings.camera_paused = settings.residents_paused = true;
settings.jitter = settings.jitter_comparison = true;
// 한 번 호출할 때마다 두 샘플 위상 중 다음 위상으로 진행한다.
if (scene.render(device, context, settings, 1.0f / 60))
{
    auto* jitterOff = scene.view(4); // 모듈 소유, 호출자가 해제하지 않는다.
    auto analysis = scene.analyze_jitter(device, context);
    if (analysis.valid) { /* 호스트 UI에 수치를 표시한다. */ }
}
```

완전히 고정된 비교를 표시하려면 render 호출을 멈추고 기존 SRV를 사용한다. `paused`는 시간 진행을 멈추지만 render 호출 자체가 시간 혼합을 수행한다는 기존 계약은 유지한다. 이 SRV들은 다음 렌더에서 내용이 바뀌며 입력 크기 변경 시 비교 텍스처도 재생성되므로 다시 조회한다.

Debug/Release 독립 데모 360프레임과 Museum 0.9.0의 308프레임 검사를 통과했다. GPU 읽기로 3개 해상도의 지터 끔 동일성, 교대 샘플 변화, 고정 기준, 초기/비중 0의 현재 영상 동일성과 비활성 view 무효화를 확인했다. 실제 NVIDIA DLSS 품질 검증은 아니다.

- 새 ZIP을 별도 TEMP 폴더에 풀고 다른 작업 디렉터리에서 실행 검사를 통과했다. EXE/셰이더의 SHA-256 일치와 로컬 진행/DB/빌드 중간 파일 미포함을 확인했다.

# 마을 에셋 출처

2026-10-06 확인. Kenney의 무료 CC0 파일에서 필요한 모델, 스킨과 애니메이션을 사용했다. 건물과 주민을 직접 제작한 에셋으로 표시하지 않는다.

| 원본 | 사용 |
|---|---|
| [City Kit (Suburban) 2.0](https://kenney.nl/assets/city-kit-suburban) | 건물 a/c/f/i, 나무 2종, 울타리, 화분, 컬러맵 |
| [Animated Characters Protagonists](https://kenney.nl/assets/animated-characters-protagonists) | characterMedium, idle/run, 스킨 3종 |
| [ufbx](https://github.com/ufbx/ufbx/tree/1d097696e33b367bb3152b175aeb2d95193f9b6e) | 개발 시 FBX 읽기, 애니메이션 평가와 스키닝. 런타임에 포함하지 않음 |

원본 라이선스는 이 폴더의 `Kenney-City-LICENSE.txt`, `Kenney-Characters-LICENSE.txt`, `ufbx-LICENSE.txt`다. 길 바닥, 외곽 산 지형, 스카이스피어, 배치, 주민 경로와 카메라는 프로젝트 코드에서 만든다.

`Setup-Village.ps1`은 고정 URL과 SHA-256으로 두 원본 ZIP을 확인하고 고정 커밋의 ufbx로 변환 도구를 빌드한다. 다운로드는 `external/`에 저장한다. 평상시 게임 빌드는 변환된 에셋만 읽으므로 네트워크가 필요 없다.

`Tools/BakeVillage.cpp`는 애니메이션 파일의 같은 이름 뼈대를 모델에 연결하고 ufbx로 스키닝한 결과를 30Hz 정점 캐시로 만든다. `.mesh`는 DVM1 매직, 정점 수, 프레임 수, 재생 길이와 프레임별 position/normal/UV 배열이다. 모듈은 두 프레임 사이를 보간하고 idle/run 사이를 전환한다. 주민은 각자의 속도에 맞춰 애니메이션 시간을 갱신한다. 모델을 단순히 위아래로 흔드는 대체 애니메이션이 아니다. 16명은 길 그래프에서 이웃 목적지를 결정하는 간단한 배회 모형이며 서로 간 충돌 회피는 포함하지 않는다.

원본을 다시 받아 재생성하려면 프로젝트 폴더에서 `./Setup-Village.ps1`을 실행한다. Visual Studio C++ v145와 Windows SDK가 필요하다. ufbx 파일은 최초 다운로드 후 캐시하며, 다른 버전으로 바꾸려면 고정 커밋과 변환 결과를 함께 갱신한다.

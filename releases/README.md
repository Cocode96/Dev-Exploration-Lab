# 실행 패키지

소스는 `experiments/`와 `tools/`, 여러 프로그램을 묶는 배포 스크립트와 버전은 이 폴더, 생성된 통합 ZIP은 루트 `dist/`에 둡니다.

| 묶음 | 현재 버전 | 포함 프로그램 | 빌드와 검증 |
|---|---|---|---|
| Dev Exploration Lab Windows | 1.1.1 | WBOIT, Update/Bone Palette, 렌더러 DLL, 보스 AI와 측정 도구 | [windows](windows/README.md) |
| Game Loop Labs | 1.0.1 | 시간 간격, 갱신 순서, 객체 수명, 충돌 후보, 로딩과 입력 재생 | [game-loop](game-loop/README.md) |

각 실험/도구의 단독 패키징은 해당 폴더의 `Package.ps1` 또는 README를 따릅니다. 두 묶음과 개별 앱의 버전은 각각 관리합니다. 패키지는 새 폴더에 풀어 실행하며 이전 버전을 덮어쓰지 않습니다. 로컬 검증과 원격 공개 배포는 별개입니다.

Qwen C++ 게임 코드 추가 학습/프로젝트 읽기/결정 기억 실험은 [별도 Python 실행 패키지 0.3.0](../experiments/python/qwen-game-finetuning/README.md)로 제공합니다. Windows의 NVIDIA GPU와 uv가 필요하며 모델과 학습 라이브러리는 첫 실행에 내려받습니다.

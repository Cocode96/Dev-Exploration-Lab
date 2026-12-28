# 실행 패키지

소스는 `experiments/`와 `tools/`, 여러 프로그램을 묶는 배포 스크립트와 버전은 이 폴더, 생성된 통합 ZIP은 루트 `dist/`에 둡니다.

| 묶음 | 현재 버전 | 포함 프로그램 | 빌드와 검증 |
|---|---|---|---|
| Dev Exploration Lab Windows | 1.1.1 | WBOIT, Update/Bone Palette, 렌더러 DLL, 보스 AI와 측정 도구 | [windows](windows/README.md) |
| Game Loop Labs | 1.0.1 | 시간 간격, 갱신 순서, 객체 수명, 충돌 후보, 로딩과 입력 재생 | [game-loop](game-loop/README.md) |
| FF7 Camera Lab | 0.5.4 | 게임 내 에디터, 카메라, 캐릭터 헤어 물리와 알파 경계 처리 | [ff7-camera-lab](ff7-camera-lab/README.md) |

각 실험/도구의 단독 패키징은 해당 폴더의 `Package.ps1` 또는 README를 따릅니다. 두 묶음과 개별 앱의 버전은 각각 관리합니다. 패키지는 새 폴더에 풀어 실행하며 이전 버전을 덮어쓰지 않습니다. 로컬 검증과 원격 공개 배포는 별개입니다.

FastAPI / C# 실시간 서버 비교는 [독립 실험 패키지 1.0.2](../experiments/python/realtime-server-benchmark/README.md)으로 제공합니다. 모의 서버, 공통 부하 발생기, 고정 의존성, 원본 측정과 한글 PNG/SVG 그래프를 포함하며 실제 게임 서버나 Unity 실행 파일은 포함하지 않습니다.

Qwen C++ 게임 코드 추가 학습/프로젝트 읽기/자동 기억 실험은 [별도 Python 실행 패키지 0.6.2](../experiments/python/qwen-game-finetuning/README.md)로 제공합니다. Windows의 NVIDIA GPU와 uv가 필요하며 모델과 학습 라이브러리는 첫 실행에 내려받습니다.

AI의 주장과 근거를 확인하고 사람 판정을 남기는 [Lab Console 0.1.1](../tools/lab-console/README.md)은 독립 로컬 패키지입니다. 갱신 순서 실험과 입력 재생 모듈만 포함합니다.

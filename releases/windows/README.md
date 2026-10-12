# Dev Exploration Lab Windows 배포판 1.1.0

Windows x64에서 `START.cmd`를 실행해 WBOIT, Update/Bone Palette, 런타임 렌더러 DLL, 보스 AI 실험을 선택합니다. 셰이더, 프리셋, 텍스처와 MSVC 런타임 DLL이 포함됩니다. Windows의 DirectX 11/12 지원 그래픽 드라이버가 필요합니다.

## 보스 AI

`Containment/run.cmd`로 전투를 실행합니다. 배포본은 이미 빌드된 EXE와 DLL을 포함하므로 Visual Studio와 `build.cmd`는 필요하지 않습니다.

Python 학습을 사용하려면 Python 3.12를 설치할 수 있는 uv와 네트워크가 필요합니다. `Containment/setup-training.cmd`가 전용 `.venv`에 CPU PyTorch/NumPy를 설치합니다. 학습 의존성은 ZIP에 포함하지 않습니다. 학습 설정과 한계는 `Containment/docs/LEAGUE.md`를 참고합니다.

## 측정 도구

Python benchmark runner는 `Python-Benchmark-Runner/`에 있습니다. Python으로 `run_experiment.py sample_experiment.json`을 실행합니다. `dx_dll_experiment.json`은 이 ZIP의 DLL 실험 실행 파일을 사용합니다. 각 실행은 DX11/12와 두 DLL 배치를 모두 수행하고 요청한 DX11 배치의 CSV 행을 반환합니다. `process_ms`에는 모든 조합의 프로세스 실행 시간이 포함되므로 특정 DLL 배치의 전환 시간으로 해석하지 않습니다.

## 데이터와 업데이트

새 버전은 별도 폴더에 압축을 풉니다. 이전 폴더를 덮어쓰거나 삭제하지 않습니다. 기존 `Containment/runs`, `models`, `policy.qtable`은 필요할 때 새 버전에 복사하고 원본은 유지합니다. 리그 재개는 새 run 폴더를 사용하며 이전 모델의 역할과 관측/행동 계약을 검사합니다. `.venv`와 빌드 출력은 이전 버전에서 복사하지 않습니다. 문제가 있으면 이전 폴더의 `START.cmd`로 돌아갈 수 있습니다.

`manifest.json`과 `SHA256SUMS.txt`는 포함 파일 및 빌드 소스의 해시를 기록합니다. 실제 공개 배포, 새 PC 설치 및 사람의 수동 조작 검증은 로컬 압축 해제 검증과 별개입니다. 프로젝트 자체에 새 라이선스를 부여하지 않으며, 사용한 외부 코드의 고지는 `Licenses/`에 있습니다.

## 소스에서 패키지 만들기

PowerShell 7과 Visual Studio C++ 빌드 도구가 필요합니다. 저장소 루트에서 `./releases/windows/Package.ps1`을 실행하면 전체 Release 재빌드 후 `dist/Dev-Exploration-Lab-v1.1.0-win64.zip`을 만듭니다. 이미 존재하는 같은 버전은 덮어쓰지 않습니다. `-SkipBuild`는 검증된 최신 Release 산출물이 있을 때만 사용합니다. 보스 AI 버전은 `Containment/VERSION`에 따로 기록합니다.

# 개발 도구

게임 제작과 반복 작업에 사용하는 도구의 실행 진입점입니다. 경로가 다른 기존 도구도 이 목록에서 함께 찾을 수 있습니다.

| 도구 | 용도 | 실행과 의존성 |
|---|---|---|
| [Effect Tool](effect-tool/README.md) | Point/Quad/Trail/Mesh 이펙트, 프리셋과 로컬 이미지 편집 | `Build.ps1`, `Run.ps1`. 빌드 시 외부 Mabinogi 엔진 체크아웃 필요 |
| [Binary Packer](sb-packer/README.md) | 파일을 `.sb` 컨테이너로 묶기 | `build.ps1` 또는 릴리즈 실행 파일. 압축, 암호화와 복원 기능은 미포함 |
| [Python benchmark runner](benchmark-runner/README.md) | 워밍업, 반복 실행, CSV와 요약 기록 | `run_experiment.py`와 JSON 설정. 현재 DLL 실험과 예제 설정 제공 |
| [Lab Console](lab-console/README.md) | AI의 주장과 근거를 보고 직접 실행한 뒤 사람 판정 저장 | `Build.ps1` 또는 로컬 패키지 0.1.0. 갱신 순서 실험과 입력 재생 모듈 연결 |

새 독립 제작 도구는 `tools/<tool-name>/`에 둡니다. 기존 도구를 이동할 때는 호출 스크립트와 설정, 문서 및 배포 경로를 함께 확인합니다. 빌드 산출물, 로컬 설정과 가져온 개인 리소스는 소스에 섞지 않습니다.

버전, 패키징과 검증 방법은 각 도구 README를 기준으로 합니다. 기능이나 동작을 변경하면 해당 도구의 검증, Release 빌드와 배포용 패키지를 함께 갱신합니다.

[실험 목록](../experiments/README.md) / [재사용 모듈](../docs/modules/README.md) / [저장소 홈](../README.md)

# Windows 통합 검증, 2026-10-12

로컬 `feature/lab-integration`에서 WBOIT, Q004, 보스 AI, Bone Palette와 Python 도구를 검증했다. Visual Studio 2026 v145 Release x64, Windows, CPU PyTorch 2.14.0+cpu/NumPy 2.5.2를 사용했다. 통합 패키지 버전은 1.1.0, 보스 AI는 0.2.1이다.

## 통합한 변경

- 보스 AI 기본 구현과 비대칭 리그 학습. 원래 worktree의 미커밋 파일 17개를 해시로 보존 확인한 뒤 복사본을 검증했다.
- WBOIT 구조 정리와 설정 팝업, 고정/공전/경로 카메라 비교. 이전 WBOIT 브랜치의 전체 트리가 후속 이력 `894fe89`와 같음을 확인해 최신 구현을 유지하고 병합 이력을 연결했다.
- Q004의 이펙트 풀, 프리셋 검사와 DLL 교체 단계 측정. 보스 AI의 선행 이력에 포함된 변경도 함께 검증했다.
- Bone Palette 작업 분할과 상대 지표. 개인 `.vcxproj.user`는 제외하고 원래 Q005 CSV는 유지했다. 파생 지표 CSV는 별도로 보존했다.
- WBOIT 추천 기준 실험. 렌더링 품질을 직접 평가하거나 안정적인 추천 성능을 입증한 모델이 아니다.

## 실제 검증

| 대상 | 결과와 근거 |
|---|---|
| Release 빌드 | WBOIT, Update/Bone, Q004 host 및 세 renderer DLL, EffectTests, Containment EXE 및 학습 DLL 재빌드 성공 |
| 보스 AI | C++ 검사, Python unittest 17개, 네 학습 모드 각각 리그 8쌍. [갱신 기록](validation/2026-10-12/boss-league-smokes.jsonl), [상세 검증과 화면](../../experiments/cpp/qlearning-boss-arena/docs/VALIDATION.md) |
| WBOIT | 고정/공전/경로 카메라마다 세 투명도 방식과 두 인스턴스 수, 각 6행. [고정](validation/2026-10-12/wboit-camera-0.csv), [공전](validation/2026-10-12/wboit-camera-1.csv), [경로](validation/2026-10-12/wboit-camera-2.csv) |
| Q004 | seed, 풀 만료/재사용, JSON 검사 통과. [현재 장면](validation/2026-10-12/dll-test-0.csv), [두 DLL 배치와 DX11/12 전환](validation/2026-10-12/dll-test-3.csv) 실행 성공 |
| Update/Bone | Update 70행, Bone 56행 및 모든 값 유한성 검사. Bone 8조건에서 세 경로의 행렬 일치. [측정 원본](../../experiments/cpp/dx11-update-break-even/reports/reference/2026-10-12-integration/README.md) |
| 반복 측정 도구 | 새 tools 경로에서 예제 10건, 현재 DLL 실제 반복 6건 모두 성공. [DLL 반복 결과](validation/2026-10-12/runner-runtime.csv). 옛 콘솔 stdout 파서도 유지 |
| WBOIT 추천 | `uv sync --frozen --dev`, pytest 6개 통과. 실제 544개 프리셋을 그룹 분할해 재학습했고 학습/평가 공유 그룹은 0. [평가](../../experiments/python/wboit-mode-recommender/results/integration-2026-10-12/SUMMARY.md) |
| 통합 ZIP | 별도 임시 폴더로 압축 해제해 manifest 파일 해시 검사, WBOIT, DLL 네 조합, Update/Bone 실행, 보스 C++/Python 검사, 짧은 리그 학습과 Python runner를 실행 |
| 보스 AI 독립 ZIP | 새 임시 폴더에서 `setup-training.cmd`로 전용 Python 환경을 설치한 뒤 unittest 17개와 GUI 실행 경로의 DQN 리그 학습 성공. 기존 프로젝트의 가상 환경을 재사용하지 않음 |

Python 기본 명령은 이 PC의 Windows Store 별칭이므로 프로젝트 전용 Python 및 uv 환경을 사용했다. 보스 EXE의 실제 화면에서 이전 빌드 재사용을 발견했고, 이후 전체 재빌드와 run 설정 검사로 단일 학습과 리그 학습을 구분했다.

## 폴더 정리와 보존

공용 `experiments/python/benchmark-runner`를 `tools/benchmark-runner`로 옮겼다. 이전 README는 안내 링크로 유지하고 기존 측정 CSV의 내용은 그대로 보존했다. DLL 예제의 오래된 실행 파일 경로와 출력 형식을 현재 프로그램에 맞게 수정했다.

Village Scene은 DLSS 프로젝트의 `.props`와 패키징 스크립트가 직접 참조한다. WBOIT 엔진/ImGui도 다른 실험이 소스로 참조하므로 실행 프로젝트의 위치는 유지했다. 소유권이나 Context 구조를 바꾸는 모듈 재설계는 이번 정리에 포함하지 않았다.

원래 DLSS 솔루션 변경과 보스 AI 원본 작업 폴더, 학습 모델 및 이전 패키지를 보존했다. 기존 브랜치를 삭제하거나 reset/rebase로 이력을 바꾸지 않았다. 릴리즈 산출물과 로컬 Python 환경은 Git에서 제외한다.

## 재현과 한계

```powershell
./releases/windows/Package.ps1
./releases/windows/Verify-Package.ps1 -Archive ./dist/Dev-Exploration-Lab-v1.1.0-win64.zip -Python ./experiments/cpp/qlearning-boss-arena/.venv/Scripts/python.exe
```

같은 버전이 이미 있으면 패키징은 중단한다. 확인용으로 다른 출력 폴더를 쓰려면 `-OutputRoot`를 지정한다. 기존 빌드가 최종 소스에서 검증된 경우에만 `-SkipBuild`를 사용한다. 검증 스크립트는 임시 압축 해제 폴더와 `verification.json`을 남긴다.

이번 검증은 기능과 패키지 연결 확인이다. 짧은 측정으로 성능의 일반적 우열, 장기 학습 수렴이나 인간 상대 품질을 주장하지 않는다. 다른 물리 PC, 수동 게임 플레이, Steam/itch.io 배포와 원격 릴리즈 업로드는 수행하지 않았다.

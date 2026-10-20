# Game Loop Labs 1.0.1

여섯 게임 루프 실험의 Windows x64 실행 패키지입니다. ZIP을 새 폴더에 풀고 `START.cmd`에서 번호를 선택합니다. 각 앱 폴더의 실행 파일도 직접 실행할 수 있습니다.

| 폴더 | 비교 |
|---|---|
| TimestepLab | 가변 시간 간격, 고정 갱신, 렌더 보간 |
| UpdateOrderLab | 이동, 애니메이션, 부착과 카메라의 갱신 순서 |
| LifecycleLab | 즉시/지연 회수와 풀 재사용 |
| BroadphaseLab | 전체 쌍과 공간 격자의 충돌 후보 |
| ResourceLoadingLab | 동기 로딩, 백그라운드 읽기와 GPU 업로드 분산 |
| InputReplayLab | 틱 입력과 난수 seed의 기록/재생 |

소스는 `experiments/cpp/game-loop/`에 있습니다. 공통 UI는 그 아래 `common/`에서 관리하고 통합 패키징은 이 폴더에서 수행합니다. 개별 실험의 빌드와 패키징 스크립트는 각 실험에 있습니다.

저장소 루트에서 PowerShell 7과 Visual Studio C++ v145/Windows SDK를 사용합니다.

```powershell
./releases/game-loop/Build.ps1
./releases/game-loop/Package.ps1
./releases/game-loop/Verify-Package.ps1 -Archive dist/GameLoopLabs-v1.0.1-win64.zip
```

`Build.ps1`은 각 앱의 Release 패키지를 만들고 새 폴더에서 검증합니다. 이미 같은 버전의 패키지가 있으면 덮어쓰지 않습니다. 이 경우 기존 패키지를 재사용할지, 변경에 맞춰 버전을 올릴지 먼저 판단합니다. `Package.ps1`은 개별 ZIP을 조합하며, `Verify-Package.ps1`은 통합 ZIP의 해시, 여섯 실행 파일의 버전과 자체 검사, 메뉴 경로를 확인합니다.

최종 ZIP은 루트 `dist/`, 개별 ZIP과 재검증 출력은 각 프로젝트의 `dist/`에 생성됩니다. 이전 버전은 남겨 두고 새 폴더에 설치하면 이전 실행 파일로 복귀할 수 있습니다. 앱 자체에는 사용자 계정이나 네트워크 서비스가 없습니다.

1.0.1은 소스 폴더 정리와 패키징 경로 갱신 버전입니다. 비교 알고리즘과 UI 동작은 바꾸지 않았습니다. 검증 범위는 [검증 기록](VALIDATION.md)을 참고합니다.

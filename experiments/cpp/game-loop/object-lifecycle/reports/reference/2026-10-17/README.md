# 2026-10-17 객체 수명 실험 원시 기록

## 환경

- Windows 11 Pro, 10.0.26200, Intel Core Ultra 9 275HX, 24 logical processors.
- Visual Studio v145, Windows SDK, x64 C++20, Release `/O2 /MT`, 경고 수준 4와 경고 오류 처리.
- 고정 스레드 affinity, 실시간 우선순위, CPU 주파수 고정 없음. 다른 앱이 실행 중인 개발 PC에서 측정.
- 실행: `LifecycleLab.exe --benchmark reports/reference/2026-10-17`.

## 파일과 단위

`summary.csv`는 3방식 x 2워크로드 x 2객체 수 x 3반복의 36행입니다. `frames.csv`는 각 조건의 600프레임, 총 21,600행입니다. 시간 열은 실제 경과 시간 µs이며 0.001µs까지 표기하지만 타이머가 그 정밀도를 보장한다는 뜻은 아닙니다. 분위수는 정렬 후 nearest-rank입니다.

- `initialization_us`: 컨테이너 준비와 초기 Entity 생성 시간. 반복마다 프로세스를 재시작하지 않으므로 OS 관점의 cold start가 아닙니다.
- `reserved_bytes`: 벡터의 예약 용량 합. 힙 Entity 공간과 allocator 부가 비용 제외. 풀 Entity 공간은 포함.
- `peak_entity_bytes`: 최대 점유 수 x 128바이트. 풀에서는 예약 공간의 일부이므로 중복 합산 금지.
- `entity_allocations/entity_frees`: 측정 구간에서 코드가 수행한 Entity별 힙 생성/삭제 횟수. 컨테이너 할당, 초기 생성과 종료 시 소멸 제외.
- 프레임 단계 `snapshot_us/requests_us/update_us/commit_us`의 합은 `total_us`. 타임스탬프 호출 비용 포함. 체크섬과 CSV I/O 제외.
- CSV `frame` 0은 워밍업 120프레임 이후 첫 측정 프레임입니다. burst의 측정 프레임 0, 60, ..., 540에서 전체 교체합니다.
- 상태 체크섬과 교체 횟수는 재현 가능 필드이며, 타이밍은 재현값 일치를 요구하지 않습니다.

## 확인한 결과

- Release/Debug 빌드 통과, 두 구성의 `--self-test` 통과.
- 꽉 찬 용량의 요청 거부, 지연 예약, 중복/범위 밖/예전 세대 핸들 거부, 삭제 직후 접근 불가, 즉시/지연 회수 경계, 생존자 갱신, 새 객체의 다음 프레임 참여, 풀 전체 초기화, 할당 카운터와 커밋 경계 검사 통과.
- 자체 검사에서 1,440프레임, Release 측정에서 21,600프레임의 모드별 상태 체크섬 일치.
- `Verify-Results.ps1`로 행 수, 프레임 키 중복, 모드별 상태, 워크로드별 할당/해제 횟수, 예상치 않은 거부 없음과 유한한 비음수 타이밍 확인.
- GUI 실행 창 생성은 확인했으나 전경 전환이 두 차례 `failed to activate captured window`로 실패. 창 상태 읽기에 Windows 잠금 화면이 나타나 UI 조작을 중단함. 장면 화면/조작 검증은 미완료이며 잠금 화면 이미지는 저장하지 않음.
- 0.1.0 후보 ZIP의 SHA-256, 모든 payload 해시, 버전, 새 폴더의 self-test, 36조건 재측정, 기준 CSV와 상태/교체 횟수 일치, 오류 종료 코드 검증 통과. 후보 위치는 `dist/candidates/2026-10-17/LifecycleLab-v0.1.0-win64.zip`이며 최종 릴리즈 확정은 GUI 확인 후 수행합니다. 후보 ZIP 안 문서는 압축 해제 검증 전 스냅샷이며 이 기록은 검증 후 갱신되었습니다.

다른 PC 설치, 화면 출력 지연, GPU 프레임 시간, 메모리 진단기나 sanitizer는 검증하지 않았습니다. 슬롯/핸들 테스트 통과를 임의의 외부 raw pointer 사용까지 안전하다는 뜻으로 해석하지 않습니다.

## 이어서 검증할 상태

작업 브랜치는 `feature/game-loop-object-lifecycle`, 시작 기준은 main `d9803a4`입니다. 앱에 연결된 기존 `game-loop-timestep` worktree를 사용합니다. 구현과 문서는 이 worktree에 미커밋으로 보존하며 최종 화면 확인 전에는 main에 병합하지 않았습니다. 통합 기준 main과 다른 체크아웃의 사용자 변경은 그대로 유지했습니다. 오늘 네 번째 실험은 시작하지 않았습니다.

[Notion 모듈화 일지 카드](https://app.notion.com/p/3fcdc8b0e16381ea82ace801cbc64266)는 앱 내부 구현, 0.1.0 후보, 화면 검증 대기로 기록했고 저장 후 본문, 부모 데이터 소스와 갤러리 설정을 다시 확인했습니다.

잠금 해제 후 Release GUI에서 요청, 갱신, 커밋의 표시, 전체 교체, 재생/정지와 초기화를 확인합니다. 검증이 끝나면 현재 문서를 반영한 최종 로컬 패키지를 기본 `dist`에 만들고, 코드와 문서를 별도 커밋한 뒤 실제 상태를 재확인하여 main에 로컬 병합합니다. 후보 패키지와 원시 결과는 덮어쓰지 않습니다.

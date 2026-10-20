# InputReplayLab | 입력 기록과 재생

원본은 120Hz, 240틱 방향/발사 입력이다. 재생 30/60/144FPS는 한 프레임에서 처리할 틱 묶음만 바꾼다. 정상은 틱마다 입력을 읽는다. 프레임 입력 재사용은 프레임 첫 입력을 여러 틱에 재사용하는 잘못된 대조군이다.

재생/한 틱 진행/슬라이더로 관찰한다. 시드 변경이나 특정 틱의 발사 입력을 뒤집으면 최초 차이를 표시한다. 최초 차이로 이동하면 해당 틱의 두 상태를 비교한다. 위치가 같아도 점수와 난수 상태는 다를 수 있다.

## API와 파일

앱 내부 정수 실험 코어다. Experiment.h/.cpp를 함께 가져오면 GUI 없이 사용할 수 있다. Recording은 uint32 시드와 Input(move=-1/0/1,fire) 벡터를 소유한다. State는 정수 x,velocity,score와 uint32 난수다. record(seed,ticks), tick(state,input), replay(recording,fps,frame_sampled), encode/decode, first_difference를 제공한다. 1..6000틱, 1..1000FPS를 허용한다. replay는 입력을 변경하지 않고 모든 틱의 State 벡터를 반환한다.

~~~cpp
auto original = Experiment::record(42, 240);
auto restored = Experiment::decode(Experiment::encode(original));
auto a = Experiment::replay(original, 120);
auto b = Experiment::replay(restored, 30);
int first = Experiment::first_difference(a, b); // 정상 -1
~~~

파일은 INPUT_REPLAY, 버전 1, 시드, 틱 수, 체크섬과 연속 틱 번호/입력이다. 버전/범위/순서, 잘린 데이터, 남는 데이터와 체크섬 불일치를 거부한다. 체크섬은 손상 검출용이며 인증 서명이 아니다. GUI는 직렬화 문자열 왕복, CLI는 실제 파일 저장/읽기를 수행한다.

## 검증과 한계

Release/Debug 자체 검사에서 4시드 x4길이 x5FPS의 80번 재생을 모든 틱의 상태로 대조했다. 첫 틱은 위치/속도/점수/난수 oracle과 비교했다. 변경한 100틱을 최초 차이로 찾고 손상 파일을 거부했다.

[summary.csv](reports/reference/summary.csv)는 3시드 x3FPS, 각 600틱의 9행이다. 파일 3개를 저장/읽은 후 모든 상태를 비교했다. tick_replay_equal은 모두 1, first_tick_difference는 모두 -1이다. 프레임 입력 재사용 대조군의 최초 차이도 기록한다.

같은 환경의 정수 코어에 대한 재현 검사다. 고정 timestep만으로 부동소수점 물리, 스레드와 플랫폼 간 결정성을 보장하지 않는다. 입력 장치 수집, 네트워크 동기화, 체크포인트와 엔진 통합은 범위 밖이다.

## 실행과 로컬 패키지

버전 0.1.1, Windows x64. dist/InputReplayLab-v0.1.1-win64.zip을 새 폴더에 풀고 START.cmd 또는 실행 파일을 연다. Direct3D 11과 Windows 맑은 고딕을 사용한다. MSVC 런타임은 정적 링크하며 ImGui MIT 라이선스를 동봉한다. 네트워크와 인증키는 필요하지 않다.

~~~powershell
./Build.ps1 -Configuration Release
./build/Release/InputReplayLab.exe --self-test
./build/Release/InputReplayLab.exe --benchmark reports/local/my-run
./Package.ps1
./Verify-Package.ps1 -Archive ./dist/InputReplayLab-v0.1.1-win64.zip
~~~

빌드는 PowerShell 7, Visual Studio v145 C++20, Windows SDK, common/과 dx11-wboit-benchmark/ThirdParty/imgui를 사용한다. [공통 UI 연결](../common/README.md)을 참고한다. 프로젝트를 직접 열어도 원본 코드 카탈로그가 생성된다. Source는 실제 코드 확인용 사본이다.

CLI는 --version, --self-test, --benchmark 출력폴더를 제공한다. 인수 오류는 2, 파일/실행 오류는 1이다. 같은 CSV는 덮어쓰므로 새 폴더를 지정한다. 새 버전은 새 폴더에 풀고 이전 폴더를 보존해 되돌릴 수 있다. 사용자 설정 파일은 없다.

## 0.1.1 경로 정리

소스를 experiments/cpp/game-loop/input-replay/로 모으고 공통 UI, 빌드와 패키징 참조를 새 경로에 맞췄습니다. 비교 코어와 UI 구현은 그대로 보존합니다. 통합 패키징은 releases/game-loop/에서 관리합니다.

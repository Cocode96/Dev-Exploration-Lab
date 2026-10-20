# BroadphaseLab | 충돌 후보 비교

한국어 비교표, 동일 장면, 설명 팝업과 실제 핵심 코드 비교를 제공한다. 객체 수, 셀 크기, 밀집도와 시드를 바꾼 뒤 조건 적용을 누른다. 입력만 바꾸면 기존 결과는 유지된다. 우측 장면은 적용한 격자를 겹친다. 호박색은 충돌에 참여한 객체다.

전체 쌍은 n(n-1)/2개를 검사한다. 격자는 AABB가 닿는 모든 셀에 등록하고 같은 셀의 쌍을 모아 정렬/중복 제거 후 겹침을 검사한다. 음수는 floor를 사용하며 경계 접촉도 충돌이다.

## API와 재사용 범위

앱 내부 실험 코어다. Experiment.h/.cpp를 함께 가져오면 GUI 없이 비교할 수 있다. scene(count,dense,seed)는 결정적 LCG 장면을 반환한다. naive(boxes), grid(boxes,cell)는 입력을 변경하지 않고 Result를 반환한다. candidates/hits는 상위 32비트 첫 ID, 하위 32비트 두 번째 ID의 쌍이다. milliseconds는 CPU ms, memberships는 셀 등록 수다. count 0..4096, 셀 16..256과 박스 범위/크기를 검증한다.

~~~cpp
auto boxes = Experiment::scene(512, false, 42);
auto all = Experiment::naive(boxes);
auto spatial = Experiment::grid(boxes, 64);
bool exact_match = all.hits == spatial.hits;
~~~

## 검증과 한계

Release/Debug 자체 검사는 144개 장면 조건, 명시적 경계/음수/0크기 결과와 잘못된 셀을 검사한다. [summary.csv](reports/reference/summary.csv)는 객체 128/512/2048, 분산/밀집, 셀 16/64/128의 18조건을 준비 실행 후 각 5회 측정한 90행이다. 순서를 번갈아 실행하고 모든 충돌 집합이 일치했다.

CPU 벽시계는 후보 생성, 격자 등록, 정렬/중복 제거, AABB 검사와 결과 저장을 포함한다. GUI 렌더링은 제외한다. 후보 전체를 보관하는 학습 구현이므로 최적화된 스트리밍 검사와 같지 않다. 밀집도가 높거나 셀이 크면 느려질 수 있다. 충돌 응답, 연속 충돌, 3D와 게임 통합은 범위 밖이다.

## 실행과 로컬 패키지

버전 0.1.1, Windows x64. dist/BroadphaseLab-v0.1.1-win64.zip을 새 폴더에 풀고 START.cmd 또는 실행 파일을 연다. Direct3D 11과 Windows 맑은 고딕을 사용한다. MSVC 런타임은 정적 링크하며 ImGui MIT 라이선스를 동봉한다. 네트워크와 인증키는 필요하지 않다.

~~~powershell
./Build.ps1 -Configuration Release
./build/Release/BroadphaseLab.exe --self-test
./build/Release/BroadphaseLab.exe --benchmark reports/local/my-run
./Package.ps1
./Verify-Package.ps1 -Archive ./dist/BroadphaseLab-v0.1.1-win64.zip
~~~

빌드는 PowerShell 7, Visual Studio v145 C++20, Windows SDK, common/과 dx11-wboit-benchmark/ThirdParty/imgui를 사용한다. [공통 UI 연결](../common/README.md)을 참고한다. 프로젝트를 직접 열어도 원본 코드 카탈로그가 생성된다. Source는 실제 코드 확인용 사본이다.

CLI는 --version, --self-test, --benchmark 출력폴더를 제공한다. 인수 오류는 2, 파일/실행 오류는 1이다. 같은 CSV는 덮어쓰므로 새 폴더를 지정한다. 새 버전은 새 폴더에 풀고 이전 폴더를 보존해 되돌릴 수 있다. 사용자 설정 파일은 없다.

## 0.1.1 경로 정리

소스를 experiments/cpp/game-loop/collision-broadphase/로 모으고 공통 UI, 빌드와 패키징 참조를 새 경로에 맞췄습니다. 비교 코어와 UI 구현은 그대로 보존합니다. 통합 패키징은 releases/game-loop/에서 관리합니다.

# ResourceLoadingLab | 리소스 로딩 비교

24개 1024x1024 P6 이미지를 읽고 RGB에서 RGBA로 변환해 Direct3D 11 텍스처로 올린다. 두 방식 순차 측정, 개별 재측정, 업로드 예산과 실제 텍스처 표시를 제공한다. 두 결과의 완료 상태를 확인하고 비교한다.

동기는 한 step에서 읽기/변환/전체 업로드를 수행한다. 백그라운드는 std::async에서 읽기와 변환을 끝낸 뒤 메인 스레드가 분할 업로드한다. 업로드 한 개 후 예산을 검사하므로 단일 작업이 오래 걸리면 초과할 수 있다.

GUI 시작 전에 Windows 임시 폴더 GameLoopResourceLab-assets-v1-1024에 파일을 생성한다. 기존 파일은 형식과 크기를 검사해 재사용한다. 파일 캐시를 비우지 않는 따뜻한 캐시 조건이다. RGB 약 72 MiB, RGBA 약 96 MiB다. 파일은 종료 후에도 로컬에 남는다.

## API와 수명

앱 내부 실험 로더다. Experiment.h/.cpp와 Windows/D3D11을 함께 연결한다. fixtures(dir,count,size), read_decode(file), load(dir,count)는 실제 파일과 제한된 P6 변환이다. 일반 PPM 주석과 임의 압축 포맷을 지원하는 범용 디코더는 아니다. 생성은 count 1..64, 크기 512/1024이며 디코드는 최대 2048과 파일 16 MiB를 제한한다.

start(device,context,dir,count,background,budget_ms) 후 매 프레임 step()을 호출한다. running(), stats(), preview()는 상태와 첫 텍스처를 제공한다. budget_ms는 0.1..20이며 중복 start는 오류다. D3D 참조를 유지하고 소멸 시 작업을 기다린 뒤 뷰/쿼리/참조를 회수한다. 즉시 컨텍스트는 메인 스레드에서만 쓴다. preview 관찰 포인터는 다음 시작/소멸까지만 유효하다.

~~~cpp
Experiment loader;
loader.start(device, context, assets, 24, true, 2.0);
loader.step(); // 앱의 매 프레임
~~~

## 측정 단위와 검증

read_ms는 파일 읽기, decode_ms는 헤더 분석과 RGBA 변환이다. cpu_submit_ms는 텍스처/뷰/쿼리 생성과 API 호출 합계다. gpu_bracket_ms는 UpdateSubresource 전후 GPU 타임스탬프 합계다. 드라이버가 기록한 구간이며 순수 전송 시간이나 디스크 시간이 아니다. disjoint/역전이면 gpu_valid=0이다.

max_step_ms는 step() CPU 함수 최대 벽시계이며 게임 전체 프레임 시간/FPS가 아니다. total_ms는 백그라운드 대기, 분할 업로드와 GPU 완료 확인을 포함한다. CLI는 렌더링 대신 Flush와 1ms 대기를 사용한다. GUI는 Present와 함께 진행하므로 완료 시간이 다를 수 있다.

Release/Debug 자체 검사는 실제 1픽셀 파일의 RGBA 값과 잘못된 치수를 검사한다. [summary.csv](reports/reference/summary.csv)는 8/24개, 512/1024크기, 2방식, 3회 반복의 24행이다. 반복마다 순서를 뒤집었다. 하드웨어 D3D11에서 모든 업로드와 쿼리를 완료했고 매 실행 첫 텍스처를 staging으로 읽어 전체 픽셀을 대조했다.

모든 이미지를 CPU 메모리에 먼저 보관한다. 스트리밍 큐, 취소, VRAM 예산, 압축 이미지/메시와 기기 손실 복구는 제공하지 않는다. GPU 오류와 30초 지연은 오류로 보고한다. 백그라운드가 총 완료 시간을 항상 줄인다는 뜻은 아니다.

## 실행과 로컬 패키지

버전 0.1.1, Windows x64. dist/ResourceLoadingLab-v0.1.1-win64.zip을 새 폴더에 풀고 START.cmd 또는 실행 파일을 연다. Direct3D 11과 Windows 맑은 고딕을 사용한다. MSVC 런타임은 정적 링크하며 ImGui MIT 라이선스를 동봉한다. 네트워크와 인증키는 필요하지 않다.

~~~powershell
./Build.ps1 -Configuration Release
./build/Release/ResourceLoadingLab.exe --self-test
./build/Release/ResourceLoadingLab.exe --benchmark reports/local/my-run
./Package.ps1
./Verify-Package.ps1 -Archive ./dist/ResourceLoadingLab-v0.1.1-win64.zip
~~~

빌드는 PowerShell 7, Visual Studio v145 C++20, Windows SDK, common/과 dx11-wboit-benchmark/ThirdParty/imgui를 사용한다. [공통 UI 연결](../common/README.md)을 참고한다. 프로젝트를 직접 열어도 원본 코드 카탈로그가 생성된다. Source는 실제 코드 확인용 사본이다.

CLI는 --version, --self-test, --benchmark 출력폴더를 제공한다. 인수 오류는 2, 파일/실행 오류는 1이다. 같은 CSV는 덮어쓰므로 새 폴더를 지정한다. 새 버전은 새 폴더에 풀고 이전 폴더를 보존해 되돌릴 수 있다. 사용자 설정 파일은 없다.

## 0.1.1 경로 정리

소스를 experiments/cpp/game-loop/resource-loading/로 모으고 공통 UI, 빌드와 패키징 참조를 새 경로에 맞췄습니다. 비교 코어와 UI 구현은 그대로 보존합니다. 통합 패키징은 releases/game-loop/에서 관리합니다.

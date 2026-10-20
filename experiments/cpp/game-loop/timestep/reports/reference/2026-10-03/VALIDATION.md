# 시간 간격 실험 검증 기록

검증일: 2026-10-03. 첫 번째 주말 실험이며 다른 실험은 착수하지 않았다.

## 환경

- Windows 11 Pro 10.0.26200, x64
- Intel Core Ultra 9 275HX
- Visual Studio 18.10.12224.181, v145, MSVC 도구 14.51.36231
- Release `/O2 /MT`, Debug `/MTd`, C++20, `/W4 /WX`
- 고정 입력 dt를 사용한 수치 실험이다. CPU/GPU 벤치마크 수치로 해석하지 않는다.

## 빌드와 수치 검증

`Build.ps1 -Configuration Release`와 `Build.ps1 -Configuration Debug`가 모두 성공했다.
두 실행 파일의 `--self-test` 결과:

```text
PASS: 1680 checks, analytical motion, collision, catch-up, interpolation and invalid dt.
```

1680은 프레임마다 반복하는 assertion까지 합한 수이며 독립 테스트 사례 1680개라는 뜻은 아니다. 3가지 FPS, 공백 유무, 3가지 갱신 방식의 18조건과 경계/반례를 검사했다.

`--benchmark reports/reference/2026-10-03`으로 `summary.csv` 18행과 `frames.csv`를 생성했다. 일정 속도 최종 위치, 가속도 적분 오차는 해석식과 대조했고, 보간 전후 고정 시뮬레이션 상태를 각 프레임에서 비교했다. 고속 7200 단위/초 조건에서는 고정 timestep도 충돌을 놓치는 반례를 확인했다.

실행 파일의 `dumpbin /dependents` 출력은 USER32.dll, GDI32.dll, KERNEL32.dll뿐이다. GPU SDK, 외부 미디어, 별도 VC++ 런타임 DLL에 의존하지 않는다.

## 화면 확인

Windows 창을 실제 실행해 세 가지 방식이 함께 그려지는 것을 확인했다. H로 공백을 끄고 1과 2로 FPS를 바꾸는 조작이 반영되었다.

- 144 FPS, 공백 있음: 가변 dt는 MISSED, 고정/보간은 HIT, 보간 지연 8.333ms.
- 30 FPS, 공백 없음: 가변 dt는 MISSED, 고정/보간은 HIT.
- 60 FPS, 공백 없음: 세 방식 모두 HIT.

![144 FPS와 100ms 공백](ui-144-stall.png)

![30 FPS 무공백](ui-30-no-stall.png)

화면은 실제 앱 캡처다. 전체 모니터의 주사율, 실제 present 간격, 사용자의 주관적 부드러움은 측정하지 않았다. 물체 표시는 실험용 도형이며 게임 배포용 아트가 아니다.

## 배포 범위

로컬 Windows x64 ZIP v0.1.0을 생성했다. `Verify-Package.ps1`로 새로운 폴더에 압축을 풀고 다음 항목을 확인했다.

- ZIP SHA-256 및 manifest에 기록한 모든 배포 파일 SHA-256 일치
- 실행 파일의 버전 0.1.0 일치
- 압축 해제 실행 파일의 self-test 통과
- 경로에 공백이 들어간 새 결과 폴더에서 18조건 재측정
- 재생성한 summary.csv와 frames.csv가 원본과 바이트 단위로 일치
- 잘못된 명령 인수에서 종료 코드 2, 출력 폴더로 기존 파일을 지정했을 때 종료 코드 1
- 압축 해제 실행 파일의 GUI를 열어 144 FPS 공백 조건의 결과 및 레이아웃 확인

```text
PASS: archive hash, payload hashes, version, extracted self-test, 18 conditions, byte-identical CSV, error exit codes.
```

같은 PC의 별도 폴더에서 검증했으며 새 Windows 설치 환경은 아니다. 원격 push, PR, GitHub Release 게시와 다른 PC 테스트는 수행하지 않았다.

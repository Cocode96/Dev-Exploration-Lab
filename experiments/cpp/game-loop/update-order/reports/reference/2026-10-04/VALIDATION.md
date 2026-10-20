# 갱신 순서 실험 검증 기록

검증일: 2026-10-04. 두 번째 주말 실험이다. 첫 번째 시간 간격 실험은 유지하고, 이후 객체 수명 실험에는 착수하지 않았다.

## 환경

- Windows 11 Pro 10.0.26200, x64
- Intel Core Ultra 9 275HX
- Visual Studio 18.10.12224.181, v145, MSVC 도구 14.51.36231
- Release `/O2 /MT`, Debug `/MTd`, C++20, `/W4 /WX`

## 빌드와 수치 검증

Release x64와 Debug x64 빌드가 성공했고 두 실행 파일에서 다음 결과를 확인했다.

```text
PASS: 62071 checks across 144 conditions; analytical transforms, source versions, pose lag and screen cancellation.
```

62,071은 각 프레임에서 반복한 assertion의 합이다. 독립 테스트 62,071개라는 뜻은 아니다. 실제 조건은 24순열 × 3 FPS × 2이동 조건, 총 144개다.

측정 명령:

```powershell
.\build\Release\UpdateOrderLab.exe --benchmark reports/reference/2026-10-04
```

summary.csv는 헤더 외 144행, frames.csv는 헤더 외 11,232행이다. 모든 프레임에서 독립 해석식과 실제 값, 소비자가 읽은 입력 버전을 대조했다. 다섯 순열 PAWC, PACW, PCAW, APWC, APCW가 의존 관계를 충족하며 오차가 없었다.

`dumpbin /dependents` 출력은 USER32.dll, GDI32.dll, KERNEL32.dll이다. 별도 VC++ 런타임 DLL이나 GPU SDK에 의존하지 않는다.

## 화면 확인

실제 Windows 창에서 월드 좌표와 화면 좌표를 나란히 확인했다.

- AWCP, 30 FPS: 무기와 카메라 월드 오차가 각각 6, 무기 화면 오차는 0, 플레이어 화면 오차는 6이었다. W와 C가 읽은 P가 한 프레임, 33.333ms 늦었다.
- 2 키로 PWAC로 전환: 무기 월드/화면 오차 약 10.035, 카메라 오차 0, W가 읽은 A가 한 프레임 늦는 것을 확인했다.
- 1 키로 PAWC로 전환: 모든 위치 오차와 입력 시간 차가 0인 것을 확인했다.

![월드 오차가 화면에서 상쇄되는 조건](ui-hidden-lag.png)

![이전 애니메이션 포즈를 읽는 조건](ui-stale-pose.png)

도형은 실험용 표시다. 실제 모니터 FPS나 사람의 체감 지연은 이 캡처로 검증하지 않는다.

## 배포 검증

Windows x64 로컬 ZIP v0.1.0을 생성하고 `Verify-Package.ps1`로 새로운 폴더에 압축을 풀어 검증했다.

- ZIP SHA-256, manifest에 기록한 모든 배포 파일 SHA-256과 버전 표시 0.1.0 일치
- 압축 해제 실행 파일의 self-test 통과
- 공백이 있는 새 결과 폴더에서 144조건 재측정
- 재생성한 summary.csv, frames.csv가 원본과 바이트 단위로 일치
- 잘못된 인수에서 종료 코드 2, 기존 파일을 출력 폴더로 지정했을 때 종료 코드 1
- 압축 해제한 실행 파일의 실제 GUI에서 AWCP 조건의 월드/화면 오차와 입력 시간 차 확인
- 프로젝트 XML, 필터 XML, PowerShell 스크립트 구문 검사 통과

```text
PASS: archive hash, payload hashes, version, extracted self-test, 144 conditions, byte-identical CSV, error exit codes.
```

같은 Windows PC의 독립 폴더에서 검증했으며 다른 PC나 새 OS 설치에서 검증한 것은 아니다. 원격 push, PR 생성, 외부 배포는 수행하지 않았다.

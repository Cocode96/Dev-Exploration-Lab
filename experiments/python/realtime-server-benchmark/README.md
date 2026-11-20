# 실시간 게임 서버 로컬 비교 실험 1.0.2

FastAPI/Uvicorn과 독립 ASP.NET Core 서버에서 같은 모의 게임을 실행하고 입력 응답, 방 상태 전송, 자원 사용량을 분리해 측정한다. Unity, 실제 게임 백엔드, DB와 경제 시스템은 사용하지 않는다. 서버는 루프백 주소에만 바인딩한다.

결과 해석은 [REPORT.md](REPORT.md), 개별 반복의 수치는 [runs.csv](reports/reference/2026-11-20/matrix/runs.csv), 중앙값과 범위는 [RESULTS.md](reports/reference/2026-11-20/matrix/RESULTS.md)에 둔다. 이 폴더는 독립 실험이며 출시 게임용 SDK가 아니다.

1.0.2에서는 그래프 8종의 제목, 축, 범례와 주석을 한글로 바꿨다. 첫 그래프의 기본 요청/응답 패널은 Y축을 0~2ms로 확대했고, 10ms 기준은 표시 범위 밖이라고 범례에 안내한다. 측정값과 통계는 1.0.0 원본 그대로다. 그래프 생성 시 맑은 고딕, Noto Sans CJK KR, 나눔고딕 또는 AppleGothic 중 설치된 글꼴을 사용하고, SVG의 글자를 도형으로 저장해 보는 PC의 글꼴에 의존하지 않게 했다.

## 설치와 실행

Windows x64, uv, .NET SDK **10.0.401**가 필요하다. Python **3.13.14**는 uv가 준비한다. .NET 및 ASP.NET Core 런타임은 **10.0.12**로 고정하고 roll-forward를 비활성화했다. 패키지의 C# EXE는 framework-dependent Release 빌드이므로 해당 런타임이 필요하다.

```powershell
# 이 README가 있는 폴더에서 실행한다.
./Setup.ps1
./Run.ps1 -Mode verify
./Run.ps1 -Mode pilot -Output reports/local/my-pilot -Duration 5 -Warmup 2
./Run.ps1 -Mode matrix -Output reports/local/my-matrix -MaxClients 256
./Run.ps1 -Mode analyze -Output reports/local/my-matrix
./Package.ps1
```

`Setup.ps1`은 기존 실험 전용 `.venv`를 동기화하고 Release publish를 수행한다. Python 직접 의존성은 `requirements.in`, 모든 전이 의존성과 다운로드 해시는 `requirements-lock.txt`에 고정한다. `global.json`, `csharp/packages.lock.json`, 프로젝트 파일은 .NET 설정을 고정한다. 버전이 최신인지 비교하는 실험이 아니라 이 조합의 실행 결과다.

최소 8개 논리 CPU를 가정한다. 다른 PC에서는 `runner.py`의 `SERVER_CPUS`와 `GEN_CPUS`, `loadgen.py`의 기본 `--cpus`를 함께 변경해야 한다. 결과 폴더는 새 이름을 사용한다. 실행 중 포트 8765가 사용 중이면 기존 프로그램을 종료하지 않고 실패한다.

`MaxClients`는 접속자 수 변화 축의 상한을 조절한다. 별도 방 크기 실험의 128명과 복합 부하 실험의 256명은 고정이다. 더 작은 PC에서 전체 범위를 줄이려면 `runner.py`의 조건 목록도 함께 조정한다.

서버만 수동 실행하려면 `.venv/Scripts/python.exe server.py` 또는 `publish/BenchServer.exe`를 사용한다. 수동 실행에는 실험 실행기가 적용하는 CPU affinity가 없으므로 공식 비교는 `Run.ps1`로 수행한다.

## 동등한 게임 규칙과 전송 계약

WebSocket URL은 `/ws?pid=0&room=0&scenario=game`이다. `scenario=echo`는 주기적 상태 전송이 없는 기본 요청/응답이다. 압축과 ping을 양쪽 모두 비활성화하고 WebSocket **binary frame 안에 UTF-8 JSON 배열**을 담는다. JSON 뒤를 ASCII 공백으로 채워 입력/ACK는 정확히 128바이트, 상태는 `128 + 64 × 방 인원`바이트다. Unity WebGL에서도 표현 가능한 단순 메시지이지만 실제 Unity 연결은 검증하지 않았다.

입력: `[sequence, operation, dx, dy, dt_ms, fishing_id]`. 모든 항목은 절댓값 1,000,000 이하의 정수다. `true`, 실수, 문자열과 잘못된 배열을 거절한다. operation은 0=기본 응답, 1=이동, 2=낚시 시작, 3=낚시 입력이다.

- 입력 순서는 증가해야 한다. 최근 128개 순서 번호의 ACK를 저장하고 중복 번호에는 원래 바이트를 반환한다. 캐시에서 사라진 오래된 번호는 거절한다.
- 위치 단위는 mm, 시작 위치는 `(0, 0)`이다. `dt_ms`는 1~200, 이동 거리의 제곱은 `(5 × dt_ms)²` 이하, 맵은 두 축 모두 -10,000~10,000이다. 따라서 입력에 선언된 시간당 5m/s를 검사한다. **실제 경과 시간에 대한 이동 예산이나 부정행위 방지는 구현하지 않았다.**
- 낚시는 서버 단조 시계로 시작 후 500ms 미만 대기, 500~1000ms 입력 허용, 1000ms 초과 실패다. 이른 입력은 실패, 유효한 입력은 성공 횟수를 한 번 증가시킨다. 이미 사용한 fishing_id나 진행 중 재시작은 거절한다. 같은 sequence 재전송은 캐시 응답, 새 sequence로 성공한 낚시를 다시 요청하면 재보상을 하지 않는다.
- 낚시 상태는 0=초기, 1=대기, 2=입력 가능, 3=성공, 4=실패다. 입력 처리와 10Hz 틱에서 시간이 지난 상태를 갱신한다.

ACK: `["ack", sequence, code, x, y, phase, fishing_id, success_count]`.

| code | 의미 |
|---:|---|
| 0 | 처리 성공 |
| 1 | 형식/타입 검증 실패 |
| 2 | 오래된 입력 순서 |
| 3 | 이동 시간/속도 위반 |
| 4 | 맵 경계 위반 |
| 5 | 낚시 ID/상태 불일치 또는 중복 보상 요청 |
| 6 | 진행 중 재시작 |
| 7 | 너무 이른 낚시 입력 |
| 8 | 알 수 없는 동작 |

상태: `["state", tick, room_id, [[pid,x,y,phase,fishing_id,success_count],...], tick_execution_us]`. 플레이어를 pid 순으로 정렬하고 **방마다 틱당 한 번 직렬화**한 바이트를 모든 방 참가자에게 보낸다. 마지막 항목은 상태 생성 틱 실행 시작 시각이다. 시계가 같은 로컬 Windows 프로세스 사이에서만 전달 지연 계산에 사용한다. 원격 배포에서는 이 계산을 그대로 사용하면 안 된다.

연결당 송신 큐 256개와 전담 writer를 사용한다. 큐가 차면 양쪽 모두 계수를 올리고 연결을 종료한다. 100ms 틱이 늦으면 지난 틱을 한꺼번에 재생하지 않고 생략한 틱 수를 기록한다. 경제/DB 작업, 충돌 판정, AI, 물리 시뮬레이션과 실제 게임 콘텐츠는 없다.

## 같은 입력 검증

`verify.py`가 536개의 고정/난수 입력을 두 구현에 넣어 **128바이트 ACK 전체**를 대조한다. 고정 입력은 이동 속도/경계, 타입, 입력 순서, 중복 캐시와 캐시 만료, 낚시 499/500/1000/1001ms 경계 및 재보상을 검사한다. C#의 `--replay`는 서버와 같은 Player를 사용하며 시험 시계만 주입한다.

실제 WebSocket 검증은 서버를 하나씩 시작해 ACK 8쌍과 2인 방 상태를 대조한다. 상태에서는 실행마다 달라지는 틱 번호와 시각만 정규화한다. 추가로 `/clock` 시각이 로컬 요청 전후 시각 사이에 있는지 서버당 10회 검사한다. 검증 결과와 입력은 `reports/reference/2026-11-20/validation/`에 보존한다.

`.venv/Scripts/python.exe -m unittest -v test_loadgen`은 연결 실패, 응답 없는 서버, 정상 종료 코드로 끊는 서버, 정상 ACK를 주입하는 4개 검사다. 무응답이어도 목표 10개를 모두 보내는지, 실패한 send를 응답 누락에 중복 합산하지 않는지 확인한다. 실제 측정은 `audit_results.py`로 목표=전송+미전송, 전송=완료+누락, 바이트 수와 원본 샘플 수를 검증한다.

## 측정 방법

- 서버는 한 번에 하나만 실행하며 논리 CPU `[2,3]`에 고정한다. FastAPI는 Uvicorn worker 1개, C#은 한 서버 프로세스와 .NET 스레드 풀, server GC를 사용하며 `DOTNET_PROCESSOR_COUNT=2`를 지정한다. Python 가상환경 launcher가 별도 프로세스로 나타나면 launcher와 실제 worker를 함께 계측한다.
- 부하 발생기는 별도 프로세스이며 `[4,5,6,7]`에 고정한다. 비동기 Python 실행 루프는 주로 한 코어를 사용하므로 CPU를 **단일 코어 100% 기준**으로 보고 병목을 판정한다. 서버 그래프는 배정한 두 CPU 합계 100%로 표시한다. affinity는 독점 예약이나 CPU 시간 quota가 아니다. 사용자 프로그램을 종료하거나 전원 설정을 바꾸지 않는다.
- Windows `timeBeginPeriod(1)`을 두 서버와 발생기 각각에 동일하게 요청한다. 초기 기본 타이머 진단과 최종 조건의 자료는 별도 폴더다. 1ms 정확도를 보장하는 설정은 아니다.
- 발생기는 CPython 3.13 `time.sleep(0.001)` 고해상도 waitable timer로 대기하는 스레드가 이벤트 루프를 깨운다. 서버 응답이 빨라 루프가 idle이 되는 경우에도 예정 입력이 OS 이벤트 루프 타이머 반올림에 의존하지 않게 한다. 이 스레드의 CPU/스레드 수는 발생기 계측에 포함한다.
- 연결 준비 3초를 확보하고 연결을 최대 32개씩 개설한다. 본 측정은 **3초 워밍업, 8초 측정, 2초 응답 drain**, 조건별 3회다. 프로세스는 매번 새로 시작한다. 각 반복/조건에서 A/B 순서를 번갈아 배치한다. 긴 운영 안정성/최대 수용량 실험은 아니다.
- echo는 순서가 증가하는 기본 요청을 보낸다. game은 이동 입력 사이에 2초마다 낚시 시작, 약 700ms 후 낚시 입력, 다음 입력에서 같은 낚시 ID를 한 번 더 요청한다. 중복 보상 요청의 정상 거절(code 5)을 통신 오류로 집계하지 않는다. 동작별 결과는 `statuses`에 모두 남긴다.
- 전체 입력의 절대 예정 시각은 `start + slot / (N × R)`이다. 응답을 기다리지 않고 연결별 송신 큐에 배치한다. 큐 포화, 연결 실패, 측정 종료로 보내지 못한 입력은 모두 목표량과 실제 전송량의 차이에 남는다. 느려진 응답에 맞춰 목표 부하를 낮추지 않는다.
- 수신, 송신과 스케줄러는 같은 발생기 이벤트 루프를 사용한다. 발생기 CPU, 예정 전송 시각 대비 지연, 미전송률을 함께 확인해야 한다. 단일 코어 CPU 평균 >85%, 전송 지연 p95 >10ms, 미전송률 >1%, 준비 시간 초과 중 하나면 `generator_suspect=true`다. 이 표시만으로 원인을 확정하지 않는다.
- 서버/발생기 CPU 시간, RSS, 스레드 수, 프로세스 수, 호스트 CPU와 가용 메모리를 250ms 간격으로 기록한다. 실행 중 다른 프로그램의 영향이나 온도/클럭은 통제하지 않는다.

### 입력 RTT와 상태 전송 지연을 분리한다

| 지표 | 정의 | 기준 |
|---|---|---|
| 입력 RTT p50/p95/p99 | send 호출 직전부터 ACK 파싱/수신까지 | **로컬 p95 <10ms** 여부를 별도 표시 |
| 예정 시각 기준 입력 지연 | 원래 전송 예정 시각부터 ACK까지 | 발생기 지연과 큐 대기도 포함 |
| 서버 틱 지연 | 예정 100ms 틱 시각보다 실제 틱 시작이 늦은 시간 | 상태 전송 전용 지표 |
| 상태 전달 지연 | 틱 실행 시작부터 클라이언트 상태 수신까지 | 직렬화, 큐 대기, 전송, 수신 처리를 포함 |
| 상태 수신 간격/초과 지연 | 연속 상태 수신 간격과 `max(0, 간격-100ms)` | 10Hz 주기 안정성, 입력 10ms 기준과 혼합하지 않음 |
| 틱 생략/수신 틱 간격 | 서버가 생략한 틱 수와 클라이언트 틱 번호의 차 | 몰림/누락 관측 |

`rtt_p95_under_10ms`는 입력 RTT에만 적용한다. 응답이 없는 요청은 지연 분포에서 빠지므로 누락/타임아웃과 반드시 함께 읽는다. 2초보다 늦은 응답과 drain 종료까지 미수신한 응답을 timeout으로 집계하고 서로 구분해 보존한다.

완료량은 측정 구간에 보낸 입력의 ACK 중 같은 구간에 받은 수와 drain을 포함한 최종 완료 수를 모두 남긴다. 목표/실제 전송/완료 그래프에는 같은 측정 구간의 ACK 처리량을 사용한다. 상태 패킷은 입력 처리량에 합산하지 않는다.

송수신량은 **애플리케이션 payload 바이트**로, WebSocket 프레임 헤더, TCP/IP와 연결 handshake는 제외한다. game의 이상적인 상태 전송량은 `N × 10 × (128 + 64K)` B/s다. 입력과 ACK는 각각 `N × R × 128` B/s다. 방이 부분적으로 찼다면 실제 방 인원을 사용한다.

## 측정 자료와 코드 위치

| 파일 | 역할 |
|---|---|
| `protocol.py`, `server.py` | Python 규칙/직렬화와 FastAPI WebSocket 서버 |
| `csharp/Program.cs` | 동일 규칙, Kestrel WebSocket, 시계 주입 검증 |
| `loadgen.py` | 공통 open-loop 부하, 수신/전송/주기 샘플 |
| `runner.py` | 순차 서버 실행, CPU 배치, 프로세스 계측, 교차 반복 |
| `verify.py`, `audit_results.py` | 규칙 동등성, 실제 계수/샘플 일관성 검사 |
| `analyze.py` | 원본 결과에서 요약 CSV, PNG/SVG와 수치 표 생성 |
| `followup.py`, `analyze_followup.py` | 256명 조건 추가 3쌍과 별도 그래프. 기존 본 측정과 섞지 않음 |
| `reports/reference/2026-11-20/*/environment.json` | OS/런타임/의존성, 전원 설정과 측정 소스 해시 |
| 각 실행의 `loadgen.json.samples.json.gz` | 원본 RTT, 예정 전송 지연, 상태 전달/간격 샘플 |
| 각 실행의 `telemetry.json` | 프로세스 시계열, 틱 시계열과 서버 카운터 |
| 각 실행의 `result.json`, `runs.csv` | 실행별 집계와 전체 CSV |
| `VERSION`, `Package.ps1`, `package.py` | 독립 버전, Release 빌드와 ZIP 생성 |

## 비교의 범위와 한계

이 실험은 언어 실행 속도만 분리하지 않는다. CPython 이벤트 루프, Uvicorn/websockets의 ASGI 경로, Kestrel/.NET 스레드 풀, JSON 직렬화기와 메모리 관리, 방 잠금 방식이 함께 포함된다. Python은 이벤트 루프에서 게임 상태를 직렬 처리하고 C#은 전역 잠금으로 같은 상태를 보호한다. 두 구현 모두 단일 월드와 연결별 송신 큐를 갖지만 구현 비용은 같다거나 최적이라고 주장하지 않는다.

핫 루프 프로파일링이나 네트워크 패킷 캡처는 하지 않는다. CPU, 방 크기, 입력량과 전달 지연의 동반 변화로 가능한 병목을 좁히며 특정 함수가 원인이라고 단정하지 않는다. TLS, 실제 인터넷, 브라우저/WebGL 실행, DB, 경제 시스템과 인증이 제외되어 **AWS 수용 인원으로 환산할 수 없다**. 로컬 p95 10ms도 최종 사용자의 게임 응답 시간과 같지 않다.

## 패키지와 복구

`Package.ps1`은 Release publish, 규칙 검증과 결과 계수 검사를 실행한 뒤 저장소 `dist/RealtimeServerBenchmark-v1.0.2-win64.zip`을 생성한다. 소스, 고정 의존성, C# 실행 파일, 원본 결과, 그래프와 문서를 포함한다. Python 환경과 .NET SDK/런타임 자체는 포함하지 않는다. 같은 버전 패키지가 이미 있으면 덮어쓰지 않는다. 새 폴더에 압축을 풀어 설치/검증하고, 문제가 생기면 이전 폴더를 그대로 사용한다. 백업할 영구 게임 데이터는 없다. 원격 push, PR, 공개 릴리즈와 배포는 수행하지 않는다.

참고: [Uvicorn 설정](https://uvicorn.dev/settings/), [ASP.NET Core WebSocket](https://learn.microsoft.com/en-us/aspnet/core/fundamentals/websockets?view=aspnetcore-10.0), [Python 단조/성능 시계](https://docs.python.org/3.13/library/time.html), [Windows QPC 시계](https://learn.microsoft.com/en-us/windows/win32/sysinfo/acquiring-high-resolution-time-stamps).

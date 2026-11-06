# 검증 기록

확인일: 2026-11-06, Asia/Seoul.

## 0.2.0 C++ 프로젝트 읽기

사용자가 지정한 `C:/Users/user/Desktop/Code/01_Game_Client/Mabinogi-Project`의 `Engine/Public`, `Engine/Private`, `Client/Public`, `Client/Private`를 연결했다. 현재 파일 1,347개, 319,523줄을 읽었고 읽기 실패/크기 초과 파일은 없었다. 복제 헤더, 다른 폴더와 에셋까지 포함한 프로젝트 전체 통계는 아니다. 각 명령이 현재 파일을 다시 읽으며 개인 설정, 발췌와 응답은 Git에서 제외한 `data/private/`, `runs/`에 저장한다.

Python 테스트 총 13개를 통과했다. 기존 데이터 테스트 6개에 검색/출처 테스트 7개를 추가했다. 산출물/외부 폴더 제외, CP949 한국어와 줄 번호, 루트 밖/누락 경로 거부, 파일 변경 반영, 중복 제거, 바이너리/크기 제한, 검색 실패/파일 제한, 토큰 한도, 인용 범위와 기존 출력/대상 프로젝트 보호를 검증했다.

| 실제 원본 모델 질의 | 원본 대조 결과 |
|---|---|
| Update_Engine에서 Update, Flush, Last_Update의 호출 순서 | 순서는 맞았다. 첫 응답은 파일 경로 인용이 없고 Flush 내부 동작을 추정해 설명했다. 지침 보강 후 응답은 출처 범위 검사를 통과했으나 Update를 121행으로 잘못 설명했다. 실제 Update는 123행이고 121행은 Priority_Update다. |
| MainApp에서 Update_Engine 호출 조건과 Game_Manager 갱신과의 순서 | m_bInitializeCompleted 조건과 Game_Manager보다 먼저 호출된다는 설명이 원본과 일치했다. 인용은 214~218행으로 호출 순서를 포함했지만 조건문 자체인 212행은 빠졌다. |

각 질문은 좁은 코드 읽기 사례이며 전체 프로젝트 이해도/게임 제작 성능 점수가 아니다. 인용 형식/범위 검사는 의미 검증이 아니라는 한계를 실제 응답에서도 확인했다. 지침 보강 전후 결과는 모두 보존했다.

보강된 첫 질문 실행 `runs/mabinogi-update-002/`는 입력 2,626토큰, 출력 143토큰, 코드 조각 3개, 생성 구간 13.34449초였다. PyTorch 최대 할당 4.95474GiB, 예약 5.16016GiB였으며 모델 로딩 시간과 다른 앱/드라이버 메모리는 포함하지 않는다. 입력/출력 합계 한도 4,096토큰, 어댑터 없음, EOS 종료를 확인했다. 8,192토큰 문맥은 검증하지 않았다.

원시 기록은 `runs/mabinogi-index-001.json`, `runs/mabinogi-update-001/`, `runs/mabinogi-update-002/`, `runs/mabinogi-caller-001/`에 있다. 답변 생성 기능은 동작하지만 자동 수정/빌드나 다중 에이전트는 구현하지 않았다.

## 0.1.0 학습 실행 기록

## 환경과 범위

- Windows 11 Pro, Intel Core Ultra 9 275HX, RAM 약 32GB.
- NVIDIA GeForce RTX 5060 Laptop GPU, VRAM 8GB, Windows 드라이버 592.01.
- 원본 모델: Qwen/Qwen3-4B-Instruct-2507.
- 학습 배포본: unsloth/Qwen3-4B-Instruct-2507-bnb-4bit, revision `f12db89cd5156e090618dded9b4367f23f8f3b33`.
- 실행 환경: Windows의 별도 Python 가상환경, CUDA 12.8용 PyTorch와 PEFT/TRL.
- 첫 학습 대상은 사용자가 선택한 C++ 게임 코드 구현과 수정이다. 실행 확인 데이터는 AI가 작성한 작은 C++ 함수 네 개다.

## 완료한 검사

- Python 데이터 검증 테스트 6개 통과: 잘못된 JSON/행 번호 보고, 빈 정답/중복 요청 거부, 학습/평가 동일 요청 거부, UTF-8 BOM/한국어 보존, 본학습에서 예제 데이터 거부, 기존 실행 폴더 보존.
- `lab.py`, `test_data.py` Python 문법 검사 통과.
- `Run.ps1`, `Package.ps1` PowerShell 구문 분석 통과.
- 예제 C++ 함수 네 개를 Visual Studio 18 Community의 MSVC `/std:c++17 /EHsc /W4`로 컴파일하고 체력, 수량, 거리, 점수의 경계값 assertion 실행 통과. 실제 게임 엔진 통합 테스트는 아니다.

## GPU 실행

모델 파일 2,653,133,894바이트의 SHA256 `f632ab95da1d8f307237094aca7c7dfa9e416b6d2f87bdd8ecda6dadfedb204d`가 배포처 LFS 해시와 일치했다.

CUDA 12.8, compute capability 12.0에서 실제 GPU 행렬 연산 결과 32.0을 확인했다. Python 3.12.13, PyTorch 2.9.1+cu128, Transformers 4.57.3, TRL 0.24.0, PEFT 0.18.0, bitsandbytes 0.48.2를 사용했다.

| 항목 | 실제 결과 |
|---|---|
| 원본 모델 추론 | C++ CanCast 함수 생성 성공 |
| 예제 학습 | C++ 함수 예제 4개로 optimizer 10단계 완료 |
| 학습 구간 시간 | 22.4336초. 모델 로딩과 데이터 처리 시간 제외 |
| 학습 평균 손실 | 2.3789255261421203 |
| PyTorch 최대 할당 메모리 | 2.94685GiB |
| PyTorch 최대 예약 메모리 | 4.40234GiB. 다른 앱/드라이버를 포함한 전체 VRAM 사용량이 아님 |
| 가중치 갱신 | 초기값이 0인 LoRA B 가중치의 변경 확인 |
| 저장과 복원 | 어댑터 저장 후 별도 프로세스에서 재로딩/추론 성공 |

원시 기록은 [smoke-run.json](reports/reference/2026-11-06/smoke-run.json)에 있다. smoke 모드의 10단계는 기본 1 epoch 설정보다 우선하며, 이 작은 데이터에서는 10 epoch로 기록됐다. 이 측정은 짧은 예제로 실행 가능성을 확인한 결과이며 긴 게임 코드의 학습 속도나 메모리를 보장하지 않는다.

## 비교 문제에서 확인한 회귀

동일한 요청으로 현재 마나와 소비 마나를 받아 사용 가능 여부를 반환하는 C++ 함수를 생성했다. 두 출력 모두 컴파일됐으나, 원본은 6개 경계 조건을 통과하고 예제 학습 어댑터는 5개만 통과했다. 학습 후 출력은 `mana >= cost` 조건을 빠뜨려 마나 3, 소비 5에서 잘못 true를 반환했다.

- [원본 출력](reports/reference/2026-11-06/baseline.txt)
- [예제 학습 후 출력](reports/reference/2026-11-06/after-smoke.txt)
- [6개 조건 비교 코드](reports/reference/2026-11-06/probe-comparison.cpp)

이 어댑터는 실행 확인용으로만 보관한다. 손실 감소를 제작 성능 향상으로 해석하지 않는다. 실제 프로젝트 데이터 학습, 다양한 C++ 작업 평가와 게임 엔진 통합은 수행하지 않았다.

## 새 환경 설치

별도 빈 폴더에 설치/실행 스크립트와 설정을 복사하고 `Setup.ps1`로 새 `.venv`를 만들었다. 캐시를 사용한 의존성 재설치, CUDA 행렬 연산과 기존 모델/어댑터를 사용한 추론에 성공했다. 동일 PC의 새 폴더 검증이며 다른 PC 설치 검증은 아니다.

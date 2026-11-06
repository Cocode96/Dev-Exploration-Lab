# Qwen 게임 제작 추가 학습 실험 0.6.2

Qwen3-4B-Instruct-2507의 Unsloth 4비트 배포본을 불러와 QLoRA 어댑터를 학습하는 실행 환경이다. CUDA 확인, JSONL 검증, 짧은 예제 학습, 사용자 데이터 학습과 어댑터 적용 추론을 제공한다. 게임을 자동 제작하거나 Unity를 조작하는 에이전트는 아직 포함하지 않는다.

RTX 5060 Laptop GPU에서 예제 10단계 학습과 어댑터 재로딩을 확인했다. 예제 학습 후 비교 문제에서는 마나 부족 조건을 빠뜨리는 회귀가 관찰됐으므로, 예제 어댑터를 제작용 모델로 사용하지 않는다. 조건과 출력은 [검증 기록](VALIDATION.md)에 보존했다.

0.2.0에서는 로컬 C++ 프로젝트의 파일 목록과 관련 코드를 검색해 원본 모델에 전달하는 기능을 추가했다. [프로젝트 연결과 질문 방법](PROJECT_CONTEXT.md)에 설정, 명령과 한계를 설명한다. Mabinogi 프로젝트의 Engine/Client 소스를 연결했으며 코드 학습이나 자동 수정은 수행하지 않는다.

0.3.0에서는 [결정과 이유의 저장/회상](DECISION_MEMORY.md)을 추가했다. 사용자 결정과 제안을 구분하고 원문, 이유, 수정 이력을 로컬 SQLite에 남긴다. 새 실행에서도 같은 저장소를 읽어 원본 Qwen의 기억 질의와 코드 질의에 전달한다. 모든 대화의 자동 수집이나 Codex 자체의 기억 설정은 아니다.

0.4.0에서는 [대화 중 자동 기억과 정정 사례 학습](CONVERSATION_LEARNING.md)을 추가했다. `./Run.ps1 talk --scope game-ai`로 대화하면 명확한 지속 요청과 선택을 자동 기록한다. 모호한 정정은 후보로 보관한다. 실제 대화 기반 QLoRA 학습을 수행했지만 뚜렷한 행동 개선은 확인되지 않아 개인화 어댑터는 선택적으로 사용한다.

## 설치와 실행

Windows, NVIDIA GPU 드라이버와 [uv](https://docs.astral.sh/uv/)가 필요하다. `Setup.ps1`이 이 폴더의 `.venv`에 Python 3.12, CUDA 12.8용 PyTorch 2.9.1, Transformers, PEFT, TRL과 bitsandbytes를 설치한다. 다른 프로젝트의 Python 환경은 수정하지 않는다. Docker나 WSL은 필요하지 않다.

PyTorch 다운로드는 약 2.7GiB, 모델은 약 2.5GiB이며 그 밖의 학습 패키지와 설치 후 공간이 필요하다. 모델 캐시는 `.cache/`, 학습 출력은 사용자가 지정한 `runs/` 아래에 보관한다. 모델과 학습 라이브러리는 배포 ZIP에 포함하지 않는다. 다운로드 이후 로컬 GPU에서 학습하며 모델 API 키는 필요하지 않다.

이 폴더에서 PowerShell로 실행한다.

```powershell
./Setup.ps1
./Run.ps1 doctor
./Run.ps1 validate --data data/smoke.jsonl
./Run.ps1 chat --prompt-file data/probe.txt --output runs/baseline.txt
./Run.ps1 smoke --output runs/smoke-001 --steps 10
./Run.ps1 chat --adapter runs/smoke-001/adapter --prompt-file data/probe.txt --output runs/after-smoke.txt
```

명령의 데이터/출력 경로는 이 폴더 기준 상대 경로를 사용한다. 기존 출력 파일과 학습 폴더를 덮어쓰지 않으므로 재실행할 때 새 이름을 지정한다. `smoke`는 1~10단계만 허용한다. 예제는 AI가 작성한 C++ 함수 네 개이며 학습 실행 확인 전용이다. 사용자 코드나 실제 엔진 검증 자료가 아니고 학습 전후 출력 차이가 제작 성능 향상을 의미하지 않는다.

## 내 데이터 학습

첫 학습 대상은 사용자가 선택한 C++ 게임 코드 구현과 수정이다. `data/private/train.jsonl`에 한 줄마다 아래 형태의 JSON을 작성한다. 입력에는 요청, C++ 표준/빌드 환경, 관련 코드와 제약을 넣고 출력에는 검토한 정답 구현을 넣는다. 아래 문장은 형식 설명이며 실제 학습용 정답이 아니다.

```json
{"prompt":"실제 요구사항과 수정 전 코드", "completion":"검토와 실행 확인을 마친 수정 코드"}
```

```powershell
./Run.ps1 validate --data data/private/train.jsonl --eval-data data/private/eval.jsonl
./Run.ps1 train --data data/private/train.jsonl --eval-data data/private/eval.jsonl --output runs/game-001
```

빈 입력/정답, 중복 요청과 학습/평가 간 동일 요청을 거부한다. 비슷한 기능의 변형까지 자동 검출하지는 않으므로 같은 작업 계열을 학습/평가 양쪽에 넣지 않는다. `train`은 예제 표시가 있는 데이터를 거부한다. 개인 데이터는 Git과 배포 패키지에 포함하지 않는다.

학습 전 토크나이저로 요청과 정답의 전체 길이를 검사한다. 한도를 넘으면 오류로 멈추며 정답을 자동으로 잘라내지 않는다. 정답 응답에만 손실을 계산한다. `--eval-data`는 검증 손실을 계산하며 생성 코드의 컴파일/게임 동작은 별도로 확인해야 한다.

## 설정과 결과

`config.json`에서 모델 ID와 revision, 입력 길이, LoRA rank/alpha, 학습률, gradient accumulation, epoch와 seed를 관리한다. 기본값은 최대 1,024토큰, rank 8, alpha 16, 학습률 0.0001, 배치 크기 1, 누적 8, 1 epoch다. 이는 8GB GPU에서 확인할 초기 설정이며 성능 최적값은 아니다.

`runs/<이름>/adapter/`에는 LoRA 가중치와 토크나이저를 저장한다. `run.json`에는 상태, 설정, 데이터 해시, 버전, 손실, 소요 시간과 PyTorch GPU 메모리 최대치를 기록한다. 시작 후 실패한 폴더도 보존한다. `checkpoints/`는 학습 라이브러리의 체크포인트다. CLI를 통한 중단 재개 기능은 아직 제공하지 않는다.

`chat`은 같은 원본 모델 revision에 선택한 어댑터를 적용한다. 생성 결과를 실행하지 않으며 코드 검토용 텍스트로 출력한다. 비교할 때 동일한 요청, 출력 길이, 양자화 설정을 사용한다. 예제 학습 어댑터는 실제 제작용으로 사용하지 않는다.

## 패키지와 업데이트

```powershell
./Package.ps1
```

문법 검사와 데이터/검색/기억/대화 검증 테스트 후 저장소 루트 `dist/QwenGameFinetuning-v0.6.2.zip`에 실행/설치 스크립트, 고정 의존성 목록, 설정과 예제/문서를 묶는다. Python 실험이므로 C++ Release 실행 파일 대신 소스 실행 패키지를 만든다. SHA256 목록과 ZIP 해시를 함께 생성하며 모델 가중치, 캐시, 사용자 데이터와 학습 결과는 제외한다.

새 버전은 새 폴더에 풀고 기존 데이터와 어댑터를 보존한다. 필요한 `data/private/`, `runs/`, `.cache/`를 복사할 수 있지만 원본은 삭제하지 않는다. `.venv`는 옮기지 않고 새 폴더에서 `Setup.ps1`로 만든다. 이전 실행 환경은 이전 패키지의 고정 의존성과 모델 revision으로 다시 실행한다. 학습 어댑터에는 해당 실행의 `run.json`을 함께 보관한다.

## 근거

- [실제 검증 기록](VALIDATION.md)
- [Qwen 모델과 Apache 2.0 라이선스](https://huggingface.co/Qwen/Qwen3-4B-Instruct-2507)
- [사용하는 Unsloth 4비트 모델 배포본](https://huggingface.co/unsloth/Qwen3-4B-Instruct-2507-bnb-4bit)
- [bitsandbytes Windows/CUDA 지원](https://huggingface.co/docs/bitsandbytes/en/installation)
- [TRL의 prompt/completion 학습](https://huggingface.co/docs/trl/sft_trainer)

0.1.0: 학습 환경과 실행 검증을 위한 초기 패키지. 게임 제작 특화 데이터와 에이전트 통합은 별도 작업이다.

0.2.0: C++ 프로젝트 목록, 식별자 검색, 토큰 한도에 맞춘 코드 발췌와 원본 모델 질의, 출처/응답 기록 추가.

0.3.0: 결정/이유/원문 저장, 버전별 수정과 철회, 새 프로세스 회상과 코드 문맥 연결 추가.

0.4.0: 로컬 대화 중 자동 기록, 정정 후보 수집, 대화별 학습/검증 분리와 개인화 어댑터 비교 추가.

0.5.0: 등록 프로젝트의 최근 편집기 관측, Git 상태와 코드 발췌를 로컬 대화에 연결했다. `/context`와 `/project`로 확인/선택/중지하며 대화 출력은 기본 1,024토큰이다. [설정과 제한](CONVERSATION_LEARNING.md#작업-맥락-하네스-050)을 참고한다.

0.6.0: 새 C++ 실험 폴더에서 `/agent 요청내용`으로 파일 생성/수정, 원본 보관, 실제 MSBuild Release 빌드와 오류 피드백을 실행한다. [설정과 사용법](CONVERSATION_LEARNING.md#파일-생성과-수정-빌드-060)을 참고한다.

0.6.1: `/Context` 등 명령의 대소문자를 허용하고 알 수 없는 명령은 모델에 넘기지 않는다. 현재 작업과 무관한 다른 프로젝트의 과거 결정은 일반 대화에서 제외한다.

0.6.2: 성공한 파일 쓰기의 코드와 diff를 모델의 다음 문맥에 중복 전달하지 않고 실제 파일을 다시 읽도록 했다. 원본 도구 이벤트와 diff는 보존한다.

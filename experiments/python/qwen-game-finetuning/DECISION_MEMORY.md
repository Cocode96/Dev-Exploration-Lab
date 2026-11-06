# 결정과 이유를 다음 대화에 연결하기

0.4.0의 `talk`에서는 명확한 지속 요청과 결정을 자동 저장한다. [자동 기억과 개인화 학습](CONVERSATION_LEARNING.md)을 참고한다. 아래는 기록을 직접 조회/수정하거나 명시적으로 입력하는 API 설명이다.

사용자가 명시적으로 저장한 결정과 이유를 모델 밖의 SQLite에 보관한다. 프로그램을 종료한 뒤 새 프로세스에서 실행해도 같은 저장소를 읽는다. 모델 가중치 학습, 모든 대화의 자동 수집, Codex 새 채팅의 자동 기억 설정은 포함하지 않는다. 이 기능은 로컬 Qwen의 `ask-memory`, `ask-project` 명령에 연결되어 있다.

## 기록 형식과 저장

`data/decision.example.json`을 `data/private/`에 복사해 실제 기록을 작성한다. 예시는 승인되지 않은 제안으로 표시되어 있으므로 그대로 저장해도 결정 질의에는 사용하지 않는다.

| 필드 | 의미 |
|---|---|
| id / scope | 결정의 고유 ID / 프로젝트 또는 주제. 같은 주제의 수정은 같은 ID 사용 |
| kind | 사용자 확정 결정은 decision, AI 제안이나 미확정안은 proposal |
| statement | 결정 내용 |
| reason | 사용자가 밝힌 이유. 알 수 없으면 null |
| source / quote | 발언 출처 / 실제 발언 원문 |
| reason_quote | 이유의 근거가 되는 quote의 정확한 부분 문자열. 이유가 없으면 null |
| tags | 질문과 관련된 기록을 우선 배치하기 위한 검색어 목록 |

원문이 실제 발언인지, 요약된 이유가 원문과 의미적으로 일치하는지는 저장자가 확인한다. 프로그램은 필드/인용 부분 문자열을 검사하며 사용자 동의를 자동 판정하지 않는다. 모델 응답은 자동으로 결정 기록에 저장하지 않는다.

```powershell
./Run.ps1 remember --record-file data/private/decision.json
./Run.ps1 memory-list --scope game-ai
./Run.ps1 recall --scope game-ai --query '프로젝트 선택 이유'
```

기본 저장소는 이 실행 환경의 `data/private/decisions.sqlite3`다. 모든 기억 명령과 `ask-project`의 `--memory-store`로 동일한 외부 경로를 지정할 수도 있다. 별도 실행 환경끼리도 같은 경로를 지정하면 같은 기록을 읽는다. `remember`, `memory-list`, `memory-retract`, `recall`은 모델/GPU 없이 Python 표준 라이브러리만으로 동작한다.

## 새 실행에서 이어가기

질문을 UTF-8 파일에 적고 실행한다. 이 PC에는 현재 대화에서 확인한 결정 두 개를 `game-ai` 범위에 저장했다. 코드 읽기 대상으로 Mabinogi-Project를 선택했으며 선택 이유는 미기록이다. 결정 기억 기능을 만드는 이유는 다음 대화에서 이어가기 위해서다.

```powershell
./Run.ps1 ask-memory --scope game-ai --question-file data/private/memory-question.txt --output runs/memory-question-002
./Run.ps1 ask-project --project-config data/private/mabinogi.json --question-file data/private/mabinogi-caller.txt --search Update_Engine --file Client/Private/MainApp.cpp --memory-scope game-ai --memory-id cpp-project --output runs/project-with-memory-002
```

`ask-memory`는 저장된 결정에 관한 질문이고 `ask-project`는 현재 코드와 과거 결정을 함께 참고한다. 저장된 결정은 현재 코드 상태의 증거가 아니다. 기존 `chat` 명령에는 기억을 자동 삽입하지 않는다. `ask-project`도 `--memory-scope`를 명시했을 때 연결한다. 다른 scope의 기록, 제안과 철회된 기록은 자동 검색에 포함하지 않는다.

질문 단어와 태그는 같은 scope의 기록 순서를 정한다. 의미 검색이 아니며 관련성이 낮은 기록도 토큰이 남으면 포함할 수 있다. `--memory-id`를 반복 지정해 원하는 기록으로 한정할 수 있다. 현재 문맥 한도 안에 들어가는 기록만 사용하고 실제 전달한 버전들을 `memories.json`에 남긴다. `ask-memory`는 누락된 기록 수를 `run.json`에 남긴다. 프로젝트 질문에서는 코드 공간을 남기기 위해 기억 선택에 더 작은 예산을 사용한다.

`--prepare-only`로 모델 실행 없이 입력을 확인할 수 있다. 응답의 `[memory:scope/id@version]` 표시는 저장된 기록을 가리킨다. ID 검사는 의미적 정확성 검사가 아니다. 이유가 null인 경우 이유를 만들어내지 않도록 지침을 주지만 모든 질문에서의 준수를 보장하지는 않는다.

## 수정과 철회

```powershell
./Run.ps1 remember --record-file data/private/decision-revised.json --expected-version 1 --note '사용자가 선택을 변경함'
./Run.ps1 memory-retract --scope game-ai --id cpp-project --expected-version 2 --note '사용자가 이 결정을 철회함'
./Run.ps1 memory-list --scope game-ai --history
```

위 명령은 사용법 예시이며 현재 결정들을 실제로 수정/철회한 기록이 아니다. 변경할 때는 목록에서 확인한 실제 최신 버전을 지정한다. SQLite 트랜잭션에서 버전을 비교하므로 다른 실행에서 먼저 수정했으면 덮어쓰지 않고 충돌을 알린다. 변경 전 기록은 보존한다. 철회는 이후 응답에서 제외하는 동작이며 이력의 물리적 삭제는 아니다. 다른 ID로 저장한 상충하는 결정을 자동으로 발견하거나 병합하지 않는다.

## 백업과 업데이트

0.3.0 ZIP에 개인 기록, DB, 질의 결과는 포함하지 않는다. 패키지를 새 폴더에 풀면 기존 저장소를 `--memory-store`로 지정하거나, 모든 기억 명령이 끝난 상태에서 `decisions.sqlite3`를 별도 위치에 복사하고 그 복사본을 사용한다. 실행 도중 DB 파일을 직접 복사하지 않는다. 종료된 저장소를 복사해 다른 위치에서 동일한 이력을 조회하는 검증을 수행했다.

저장 시각은 UTC의 `recorded_at`에 남긴다. 이는 결정 자체가 내려진 시각이 아니라 저장 시각이다. 최초 버전은 1이며 이력은 계속 증가한다. 현재 스키마 버전은 1이고 다른 스키마 버전의 DB는 거부한다. 기존 0.2.0 패키지와 학습 결과는 유지한다.

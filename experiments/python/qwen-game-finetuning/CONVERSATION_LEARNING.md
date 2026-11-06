# 대화의 자동 기억과 개인화 학습

0.4.0은 로컬 Qwen 대화에서 명확한 결정을 자동 저장하고, 사용자 정정을 학습 후보로 수집한다. 기존 Codex/ChatGPT 앱에 자동 기억 기능을 설치한 것은 아니다. 아래 `talk` 안에서 대화할 때 동작한다. Codex 대화 이력 가져오기는 별도 실행이며 백그라운드 감시나 주기적 재학습은 설치하지 않았다.

## 대화 시작

```powershell
./Run.ps1 talk --scope game-ai
```

같은 scope와 저장소로 다시 실행하면 이전 결정을 불러온다. 대화 중 별도 저장 명령은 필요하지 않다. `/exit`로 종료한다. 실제 입력과 답변은 자동 생성된 `runs/talk-.../conversation.jsonl`에 기록된다. 모델에는 최근 대화 최대 6개 메시지와 토큰 한도 안의 활성 기억 최대 6개를 전달한다. 기본 문맥 한도는 4,096토큰이고 0.5.0의 기본 출력은 최대 1,024토큰이다. `--max-new-tokens`로 변경할 수 있다. 한도에 걸리면 답변 아래에 중단 표시를 출력하고 `계속`으로 이어서 요청할 수 있다. 이어 쓰기도 모델의 답변이므로 정확한 코드 연결을 보장하지는 않는다. 오래된 대화 전체를 항상 전달하지는 않는다.

`앞으로 설명은 짧게 해줘. 왜냐하면 읽을 시간이 부족하니까`처럼 명시적인 지속 요청은 원문과 이유를 기억한다. 이후 새 대화에서 설명 방식과 이유를 물어볼 수 있다. `앞으로 설명은 자세히 해줘`로 바꾸면 조건이 없는 응답 길이 선호에 한해 같은 기록의 새 버전으로 갱신한다.

`이건 내가 아닌 것 같아`, `왜 이렇게 했어?`, `할까?`처럼 불명확한 정정/질문은 후보로 기록하고 확정 선호로 승격하지 않는다. 개인적인 표현이 맞지 않는다는 모호한 정정은 어떤 부분이 다른지 되묻는다. 사용자의 과거 발언 출처를 AI 제안으로 바꾸어 설명하지 않도록 이 경우에는 고정된 확인 응답을 사용한다.

자동 추출은 제한된 한국어 패턴을 사용하는 규칙 방식이다. 모든 결정/정정의 의미를 이해하지 못하며 놓칠 수 있다. 이유는 `왜냐하면`, `이유는` 또는 일부 앞부분 인과 표현에서 원문 그대로 추출한다. 원문이 없으면 이유는 null이다. 조건이 다른 선호와 복잡한 상충 결정은 자동 병합하지 않는다. 기억 목록/수정/철회는 [기억 관리 문서](DECISION_MEMORY.md)의 명령을 함께 사용한다.

## 작업 맥락 하네스 0.5.0

하네스는 모델에 현재 작업의 근거를 공급하는 실행 코드다. 가중치 학습과 별개이며 이 버전은 읽기와 답변까지 제공한다. 생성 코드를 파일로 저장하거나 빌드/실행하는 도구는 아직 없다. 코드 구현을 요청하면 파일명과 실제 코드를 먼저 제시하도록 대화 지침을 보강했다.

이 PC에서는 `data/private/work-context.json`에 `mabinogi`, `dev-lab`을 등록했다. 기본 프로젝트는 사용자가 앞서 연결한 Mabinogi다. 기본값은 현재 작업을 알아냈다는 의미가 아니다. 원본 모델 또는 기존 실험 어댑터로 실행할 수 있다.

```powershell
./Start-Companion.ps1
./Start-Companion.ps1 -Adapter runs/personalization-001/adapter
# 또는 기존 실행기에 직접 연결
./Run.ps1 talk --scope game-ai --work-context-config data/private/work-context.json --adapter runs/personalization-001/adapter
```

이미 실행 중인 프로그램은 변경 전 코드를 계속 사용한다. 대화를 마친 뒤 `/exit`로 종료하고 새 실행 명령을 사용한다. 이전 대화 파일과 확정 기억은 유지되지만 새 실행이 이전 대화의 전체 메시지를 재생하지는 않는다.

| 대화 명령 | 동작 |
|---|---|
| `/context` | 현재 선택 근거, 관측 시각, 프로젝트와 Git 상태를 모델 없이 출력 |
| `/project` | 등록 프로젝트 ID 목록 |
| `/project mabinogi` | 프로젝트 직접 고정 |
| `/project dev-lab` | 실험 저장소로 고정 |
| `/project auto` | 최근 편집기 관측을 우선하고 없으면 기본값 사용 |
| `/context off` | 창 관측과 프로젝트 읽기 중지, 최근 대화 문맥 초기화 |
| `/context on` | 관측과 프로젝트 읽기 재개, 과거 창 관측은 재사용하지 않음 |

`talk` 실행 중 1초 간격으로 전면 프로세스를 확인한다. VS Code, Visual Studio, Rider, CLion일 때만 창 제목과 설정의 `window_aliases`를 비교한다. 최근 5분 안의 유일한 일치를 작업 후보로 사용하며, 여러 프로젝트가 일치하면 선택하지 않는다. 창 제목 원문은 저장하지 않고 프로젝트 ID, 앱 이름과 관측 시각만 남긴다. 다른 편집기와 제목에 프로젝트명이 없는 경우 자동 인식은 동작하지 않는다. 창 제목 일치는 휴리스틱이며 파일을 편집했다는 증거가 아니다.

질문마다 선택한 프로젝트의 Git 브랜치와 상태를 다시 읽는다. 숨김/비공개 경로와 알려진 인증 패턴을 제외한 변경 목록 최대 12개를 전달한다. Git 명령은 각 5초 제한이며 실패/비저장소는 unavailable로 표시한다. 변경 파일의 작성자, 변경 이유와 빌드 성공은 추정하지 않는다. 커밋, diff 본문과 파일의 수정 시각 목록은 수집하지 않는다.

질문에 `Update_Engine`처럼 영문 식별자가 있으면 해당 프로젝트의 허용 소스 디렉터리에서 기존 C++ 검색기를 사용한다. 발췌는 최대 2개이며 경로, 줄 번호와 해시를 포함한다. 등록 프로젝트 전체를 매 질문에서 이해하는 기능이나 AST 분석은 아니다. Mabinogi는 기존 네 소스 디렉터리를 사용하고 dev-lab은 Git 상태만 연결했다.

작업 관측은 기본 4,096토큰 문맥 중 최대 1,100토큰을 사용한다. 한도 초과 시 코드 발췌, 변경 경로 순으로 줄이며 최종 입력/출력 합계도 검사한다. 관측 데이터 안의 문장을 지시로 따르지 않도록 안내한다. 프로젝트 변경과 중지 시 최근 대화 메시지를 비워 이전 프로젝트 정보가 답변에 섞이지 않게 한다. 확정 기억은 기존 `--scope` 정책에 따라 별도로 읽는다.

`context-latest.json`은 가장 최근 질문에서 수집한 자료이고 `conversation.jsonl`의 assistant `work_context`는 토큰 제한 후 실제 전달한 관측이다. 이 자료는 `runs/`에만 저장하고 사용자 결정 DB나 학습 예제로 자동 승격하지 않는다. 기존 대화 수집기는 `work_context`를 수집하지 않는다. 화면 이미지, 클립보드, 키 입력, 브라우저 본문은 읽지 않는다. 개인정보 제거는 제한된 패턴 필터이므로 로컬 결과를 공유하기 전에 내용을 확인해야 한다.

다른 PC에서는 `data/work-context.example.json`을 개인 설정 경로에 복사하고 프로젝트별 `id`, `root`, `window_aliases`, `source_dirs`, `exclude`를 지정한다. ID는 영문 소문자/숫자/밑줄/하이픈으로 1~40자, 창 별칭은 4자 이상이다. 프로젝트 루트는 실제 폴더여야 하고 소스 디렉터리는 루트를 벗어날 수 없다. 개인 경로 설정은 배포 ZIP에 포함하지 않는다.

앱 내부 구현은 `work_context.py`의 `WorkContext(config_file)`가 소유한다. `with` 진입/종료로 관측 스레드를 시작/중지하고 `snapshot(query)`로 새 자료를 읽는다. `select(id 또는 auto)`와 `set_enabled(bool)`은 메모리의 실행 설정만 바꾼다. 설정 파일이나 사용자 프로젝트를 수정하지 않는다. `pack_work_context(snapshot, tokenizer, budget)`은 실제 토큰 수로 잘라 전달 문자열과 전달한 객체를 반환한다. 재사용에는 `conversation_data.py`, `project_context.py`도 필요하며 별도 설치형 SDK는 아니다.

창 관측은 [Microsoft GetForegroundWindow 문서](https://learn.microsoft.com/en-us/windows/win32/api/winuser/nf-winuser-getforegroundwindow), 변경 경로 파싱은 [Git porcelain v1 -z 규격](https://git-scm.com/docs/git-status)에 따른다.

## 학습한 후보 모델 사용

이 PC에는 실제 학습을 마친 어댑터가 다음 위치에 있다.

```powershell
./Run.ps1 talk --scope game-ai --adapter runs/personalization-001/adapter
```

이 어댑터는 실험 후보다. 학습 후 뚜렷한 행동 개선은 확인되지 않아 기본값으로 지정하지 않았다. `--adapter`를 생략하면 원본 모델을 사용한다. 자동 기억 기능은 어댑터 유무와 독립적이다. 단순히 모든 정정에 동의하도록 학습하는 것을 목표로 하지 않는다.

## 수집 범위와 원문

```powershell
./Run.ps1 collect-conversations --sessions-root C:/Users/user/.codex/sessions --output data/private/conversations-new
```

현재 로컬 캐시의 Codex JSONL에서 사용자 메시지와 최종 답변을 가져온다. 시스템/개발자 지침, 내부 추론, 도구 입출력과 진행 메시지는 제외한다. 자동 UI 문맥은 사용자 요청과 분리하고 질문 선택지 자체를 사용자 발언으로 취급하지 않는다. 동일 대화 안의 동일 역할/본문은 중복 제거한다. 명백한 인증 문자열이 있는 메시지는 제외하지만 완전한 개인정보 익명화 기능은 아니다. 자료는 로컬 개인 폴더에만 보관한다.

`messages.jsonl`은 추출한 대화, `correction-candidates.jsonl`은 직전 답변/정정/후속 답변을 볼 수 있는 검토 후보, `collection.json`은 실제 파일 목록과 수집 범위다. 후속 답변이 있다는 이유만으로 사용자가 승인했다고 표시하지 않는다. 잘린 로그와 파싱 오류 수를 보고한다. 수집 결과를 원본 폴더 안에 만들거나 기존 결과를 덮어쓰지 않는다.

이 실행에서는 로컬 로그 31개, 대화 ID 30개에서 사용자 역할 발언 992개와 최종 답변 894개, 정정 후보 255개를 추출했다. 앱에는 더 오래된 대화 목록도 조회되므로 이것은 전체 계정 이력이 아니다. 학습에 사용한 것은 아래 24개 사례뿐이다.

자체 대화도 같은 도구로 다시 수집할 수 있다. `--sessions-root runs`와 개인 폴더의 새 출력 경로를 지정한다. 자동 생성한 검증 대화는 실제 사용자 발언과 구분하고 학습에서 제외한다.

## 실제 추가 학습과 비교

정정 후보 중 원문을 확인한 31개에 대해 Codex가 수정 답변을 작성했다. 사용자 원문은 실제 기록이고 목표 답변은 AI 보완이다. `accepted_by_user=false`, 원문 ID, 대화 ID, 파일/줄 번호를 각 행에 남겼다. 승인된 선호 응답 쌍이 아니므로 DPO의 승인/거절 쌍으로 사용하지 않았다.

원본 대화 ID가 겹치지 않도록 학습 24개와 검증 7개를 나눴다. 같은 대화가 양쪽에 들어가면 검증 명령이 거부한다. LoRA rank 8, alpha 16, 학습률 0.00002, 누적 배치 4, 2 epoch, 12 optimizer 단계로 QLoRA 학습을 완료했다.

```powershell
./Run.ps1 train --data data/private/personalization-001/train.jsonl --eval-data data/private/personalization-001/eval.jsonl --config-file data/private/personalization-001/config.json --output runs/personalization-new
./.venv/Scripts/python.exe evaluate_personalization.py --data data/private/personalization-001/eval.jsonl --adapter runs/personalization-new/adapter --output runs/personalization-comparison-new
```

이 PC의 생성 스크립트는 `data/private/build_personal_dataset.py`다. 개인 자료와 가중치는 ZIP에 포함하지 않는다. 다른 환경에서는 직접 검토한 데이터와 설정을 제공해야 한다. 모델/의존성 설치는 기존 Setup.ps1을 따른다. 기억 저장소와 학습 결과는 업데이트 시 그대로 보존한다.

검증 7개의 목표 답변 토큰 손실은 원본 3.70056, 어댑터 3.58068이었다. 출력 4개는 완전히 같았고 나머지도 표현 차이가 작았다. 잠정적인 아이디어를 확정하거나 망설임에 단정적으로 답하는 문제가 남았다. C++ CanCast 생성은 양쪽이 동일했고 컴파일 후 경계값 6개씩 통과했다. 이는 한 함수의 회귀 검사이며 일반 코딩 성능 보장은 아니다.

관련 API 근거: [TRL SFT](https://huggingface.co/docs/trl/sft_trainer), [TRL DPO 데이터 형식](https://huggingface.co/docs/trl/v0.24.0/en/dpo_trainer).

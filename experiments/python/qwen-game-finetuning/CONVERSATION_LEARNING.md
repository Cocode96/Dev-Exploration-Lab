# 대화의 자동 기억과 개인화 학습

0.4.0은 로컬 Qwen 대화에서 명확한 결정을 자동 저장하고, 사용자 정정을 학습 후보로 수집한다. 기존 Codex/ChatGPT 앱에 자동 기억 기능을 설치한 것은 아니다. 아래 `talk` 안에서 대화할 때 동작한다. Codex 대화 이력 가져오기는 별도 실행이며 백그라운드 감시나 주기적 재학습은 설치하지 않았다.

## 대화 시작

```powershell
./Run.ps1 talk --scope game-ai
```

같은 scope와 저장소로 다시 실행하면 이전 결정을 불러온다. 대화 중 별도 저장 명령은 필요하지 않다. `/exit`로 종료한다. 명령은 대소문자를 구분하지 않아 `/Context`, `/Project`, `/Exit`도 동작한다. 실제 입력과 답변은 자동 생성된 `runs/talk-.../conversation.jsonl`에 기록된다. 모델에는 최근 대화 최대 6개 메시지와 토큰 한도 안의 활성 기억 최대 6개를 전달한다. 기본 문맥 한도는 4,096토큰이고 0.5.0의 기본 출력은 최대 1,024토큰이다. `--max-new-tokens`로 변경할 수 있다. 한도에 걸리면 답변 아래에 중단 표시를 출력하고 `계속`으로 이어서 요청할 수 있다. 이어 쓰기도 모델의 답변이므로 정확한 코드 연결을 보장하지는 않는다. 오래된 대화 전체를 항상 전달하지는 않는다.

`앞으로 설명은 짧게 해줘. 왜냐하면 읽을 시간이 부족하니까`처럼 명시적인 지속 요청은 원문과 이유를 기억한다. 이후 새 대화에서 설명 방식과 이유를 물어볼 수 있다. `앞으로 설명은 자세히 해줘`로 바꾸면 조건이 없는 응답 길이 선호에 한해 같은 기록의 새 버전으로 갱신한다.

`이건 내가 아닌 것 같아`, `왜 이렇게 했어?`, `할까?`처럼 불명확한 정정/질문은 후보로 기록하고 확정 선호로 승격하지 않는다. 개인적인 표현이 맞지 않는다는 모호한 정정은 어떤 부분이 다른지 되묻는다. 사용자의 과거 발언 출처를 AI 제안으로 바꾸어 설명하지 않도록 이 경우에는 고정된 확인 응답을 사용한다.

자동 추출은 제한된 한국어 패턴을 사용하는 규칙 방식이다. 모든 결정/정정의 의미를 이해하지 못하며 놓칠 수 있다. 이유는 `왜냐하면`, `이유는` 또는 일부 앞부분 인과 표현에서 원문 그대로 추출한다. 원문이 없으면 이유는 null이다. 조건이 다른 선호와 복잡한 상충 결정은 자동 병합하지 않는다. 기억 목록/수정/철회는 [기억 관리 문서](DECISION_MEMORY.md)의 명령을 함께 사용한다.

## 작업 맥락 하네스 0.5.0

하네스는 모델에 현재 작업의 근거를 공급하는 실행 코드다. 가중치 학습과 별개이며 작업 맥락 하네스는 읽기와 답변을 담당한다. 0.6.0의 파일 생성/수정과 빌드는 아래 `/agent` 도구 연결을 사용한다. 코드 구현을 요청하면 파일명과 실제 코드를 먼저 제시하도록 대화 지침을 보강했다.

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

## 파일 생성과 수정, 빌드 0.6.0

`/agent 요청내용`은 실제 파일 도구와 빌드를 호출한다. 일반 대화는 기존처럼 답변/기억용이며 파일을 바꾸지 않는다. 작업 대상은 `--agent-config`의 폴더로 고정하고 편집기 창 추정이나 `/project`로 쓰기 대상을 바꾸지 않는다.

이 PC에서 사용자가 선택한 새 C++ 실험 폴더는 `C:/Users/user/Desktop/Code/01_Game_Client/Qwen-Game-Sandbox`다. `src/`의 소스와 `GameSandbox.vcxproj`를 만들었다. Mabinogi는 읽기 대상으로 유지하고 파일을 수정하지 않는다. 기본 관측 대상도 sandbox로 등록했다.

다른 PC에서는 Visual Studio C++ 빌드 도구와 Windows SDK를 설치한 후 비어 있는 새 폴더로 초기화한다. 기존 폴더/설정은 덮어쓰지 않는다. 이 초기 어댑터는 기존 Git 저장소 내부를 거부한다. 기존 저장소의 브랜치/커밋 정책을 구현하지 않았으므로 Git 저장소를 임의로 만들지 않는다.

```powershell
./Setup-CodeSandbox.ps1 -Root C:/Code/Qwen-Game-Sandbox
./Start-Companion.ps1 -Adapter runs/personalization-001/adapter
```

어댑터가 없는 환경에서는 `-Adapter`를 생략한다. 설정은 `data/private/code-agent.json`에 저장하며 root, 발견한 MSBuild.exe 전체 경로, 고정 프로젝트 파일의 SHA256을 포함한다. Start-Companion은 이 파일이 있을 때 agent 도구를 연결한다. 현재 폴더와 관계없이 실행하려면 PowerShell의 `&` 다음에 Start-Companion.ps1 전체 경로를 따옴표로 지정한다.

```text
/agent src/main.cpp를 읽고 창 제목을 My Game으로 바꾼 뒤 빌드해줘
/agent src/PlayerStats.h에 최대 체력을 넘지 않는 회복 함수를 만들고, 실제 사용되는 소스에서 include한 뒤 빌드해줘
```

모델이 제공된 함수 도구 중 하나를 선택하면 하네스가 인자를 검사하고 실행 결과를 돌려준다. 기본 최대 12단계다. 도구 결과/이전 코드가 문맥 한도를 넘으면 오래된 도구 호출 쌍을 빼고 원래 요청과 최근 결과를 유지한다. 최신 결과만으로도 한도를 넘으면 오류로 종료한다. 긴 파일을 임의로 잘라 덮어쓰지 않는다. 함수 호출 출력이 토큰 제한에 잘리면 실행하지 않고 작은 호출로 다시 시도하도록 안내한다.

| 도구 | 입력과 동작 |
|---|---|
| list_files | 인자 없음. src 아래 지원 파일 최대 200개 목록 |
| read_file | path. UTF-8 전체 파일과 SHA256 반환, 기존 파일 수정 전 필수 |
| write_file | path, content. 새 파일 생성 또는 읽은 기존 파일 전체 교체 |
| edit_file | path, old, new. 정확히 한 번 일치하는 구간만 교체 |
| build | 인자 없음. 고정 프로젝트의 Release x64 빌드와 실제 진단 반환 |

쓰기 확장자는 `.cpp`, `.h`, `.hpp`, `.inl`이며 파일당 최대 16KiB다. src 상대 경로만 받고 상위 경로, 절대 경로, ADS, 예약 파일명과 링크를 거부한다. 기존 파일이 마지막 읽기 이후 달라졌으면 덮어쓰지 않는다. 기존 UTF-8 BOM/CRLF는 보존한다. 경로 검사와 프로젝트 잠금은 도구의 보호 장치이며 OS 권한을 격리하는 보안 샌드박스는 아니다. 모델에게 임의 셸, 외부 전송, 파일 삭제와 실행 파일 시작 도구를 제공하지 않는다.

빌드는 설정된 MSBuild.exe에 고정 인자만 전달한다. 프로젝트 파일 해시와 소스/출력 경로의 링크를 검사하고 120초 제한을 둔다. 시간 초과 시 Windows 자식 프로세스까지 종료를 시도한다. 종료 코드 0, 실행 파일 존재, 빌드 중 소스 미변경을 모두 확인해야 passed다. 실패하면 기존 실행 파일이 남아 있어도 성공 산출물로 보고하지 않는다. 실패 진단은 모델에 돌아가 수정/재빌드에 사용할 수 있다. 모델이 빌드를 빠뜨리거나 마지막 빌드 후 수정했으면 하네스가 최종 빌드를 실행한다.

결과는 `runs/talk-.../agent-.../`에 남는다. `events.json`은 실제 호출/결과, `result.json`은 변경 파일/빌드 상태와 모델 요약, `change-*.diff`와 `change-*.json`은 수정 근거, `before-*.bin`은 해당 수정 직전 원본 바이트다. `build-*.log`는 전체 빌드 로그이고 JSON은 종료 코드/산출물 해시다. 중간 실패 때 이미 성공한 파일 수정은 유지하므로 변경 목록과 로그를 확인한다. 복구는 두 대화 프로세스를 모두 종료한 뒤 백업 원본과 현재 파일을 비교하여 수행하며 자동 undo는 없다.

대화에는 실제 파일/빌드 결과를 표시한다. 모델의 자유 형식 완료 주장은 기록에만 남기며 빌드 통과를 요구사항 전체 충족으로 승격하지 않는다. `built`는 변경 후 빌드 통과, `build_failed`는 변경했으나 빌드 실패, `no_changes`는 파일 변경 없음, `error`/`interrupted`는 실행 오류/중단이다. 단계 제한도 별도 기록한다. 게임 동작, 재미와 모든 요구사항 충족은 별도 검증이 필요하다.

도구 상태는 작업별 `CodeWorkspace(config_file, output)`가 소유한다. `locked()` 동안 한 프로젝트에서 한 작업만 실행하고, `run_agent(request, workspace, generate)`가 모델/도구 반복을 수행한다. `model_generator`는 현재 로드된 Qwen/어댑터를 재사용하므로 별도 모델을 올리지 않는다. 앱 내부 모듈이며 재사용에는 code_agent.py, conversation_data.py와 초기화용 templates 두 파일이 필요하다. 프로세스가 강제 종료되어 `.qwen-agent.lock`이 남으면 기록된 PID가 종료된 것을 확인한 후 해당 잠금 파일만 정리한다.

MSBuild 호출 방식은 [Microsoft 명령줄 문서](https://learn.microsoft.com/en-us/visualstudio/msbuild/msbuild-command-line-reference)에 따른다. 모델 도구 호출과 생성 코드 품질은 별개이며 [기본 모델 카드](https://huggingface.co/Qwen/Qwen3-4B-Instruct-2507)를 참고한다.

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

## 0.6.1 현재 작업과 과거 프로젝트 기억

`/Context`가 모델 질문으로 넘어가던 문제를 고쳤다. 모든 대화 명령의 이름은 대소문자를 구분하지 않고, 알 수 없는 슬래시 명령은 안내만 출력한다. `/context`는 모델을 호출하지 않고 실제 관측 데이터를 표시한다.

일반 대화에서는 현재 관측 프로젝트와 다른 등록 프로젝트의 이름이 포함된 과거 결정을 기본적으로 제외한다. 해당 프로젝트를 직접 언급하거나 과거 선택을 물으면 다시 참고할 수 있다. 원본 기억은 삭제/변경하지 않는다. 과거의 코드 참고 대상과 현재 파일을 만들 대상을 같은 것으로 취급하지 않으며, 두 대상이 다르다는 이유로 재선택을 요구하지 않는다. 문자열과 등록 프로젝트 별칭에 의존하는 필터라 모든 프로젝트 관계를 의미적으로 분류하지는 않는다. `/agent`의 쓰기 대상은 별도 설정에 고정된다.

## 0.6.2 큰 파일 쓰기 이후의 문맥

성공한 write_file/edit_file의 코드와 diff는 events.json에 온전히 남기되 다음 모델 요청에는 완료된 도구 이름, 파일 경로와 해시만 전달한다. 소스가 필요하면 read_file로 현재 파일을 다시 읽는다. 읽기 결과와 실패한 쓰기의 결과는 이 축약 대상이 아니다. 큰 파일의 쓰기 호출과 같은 내용의 diff가 동시에 최근 문맥을 차지해 다음 단계 전에 종료되던 현상을 줄였다. 문맥 한도 자체를 없애거나 모델의 DX12 API 지식을 개선한 것은 아니다.

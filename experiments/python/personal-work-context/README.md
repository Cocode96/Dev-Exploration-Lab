# 나의 작업 기억 / Personal Work Context 0.1.0

Codex와 작업하면서 나온 이해 근거와 정정을 로컬에 보관하고 다음 대화에서 관련 내용만 검색해 전달한다. 지침만으로 기억 조회를 맡기지 않고 공식 SessionStart/UserPromptSubmit 훅을 사용한다. 별도 모델, API 키, 임베딩 서비스와 마이크가 필요 없다.

## 설치와 시작

Windows와 Python 3.12 이상, 사용자 훅을 지원하는 Codex가 필요하다. 저장 경로는 기본 `%LOCALAPPDATA%/PersonalWorkContext`, 훅 설정은 `~/.codex/hooks.json`이다.

```powershell
python -X utf8 install.py
./Open-Dashboard.ps1
```

설치기는 버전별 실행 파일을 별도 폴더로 복사하고 기존 훅을 보존해 두 이벤트를 등록한다. 개인 DB와 Codex 내부 DB/신뢰 설정은 건드리지 않는다. Codex의 훅 검토 화면에서 등록된 명령을 확인하고 신뢰해야 실행된다. CLI에서는 `/hooks`를 사용한다. 설치기가 승인을 대신하거나 검토 절차를 우회하지 않는다. 이미 열린 앱/대화의 적용 시점은 호스트에 따라 다르므로 새 대화에서 실행 기록을 확인한다.

화면에서 원문/출처 확인, 내용 수정, 후보 확인, 철회와 후보로 복원, 검색 미리보기, 수집/전달 중지가 가능하다. 수정은 현재 revision과 일치해야 하며 변경 전 기록을 남긴다. 철회한 기록은 동일 이벤트가 재전송되어도 부활하지 않는다. 대화 밖 아이디어 수집과 음성 녹음은 사용자 보류에 따라 제공하지 않는다.

## 자동 수집과 구분

UserPromptSubmit이 받은 사용자 텍스트에서 제한된 한국어 표현을 찾는다. `나는 Qwen을 잘 모르겠어` 같은 단순한 자기보고만 자동으로 참고한다. 자기보고는 해당 사용자가 말했다는 근거이며 실제 능력 판정이 아니다. 복잡한 자기보고, 설명 선호와 정정 표현은 후보로 남기며 확인 전에는 모델에 전달하지 않는다. 일반 대화, 동의, AI가 작성한 코드/설명과 빌드 성공은 이해 완료의 근거로 수집하지 않는다. 첨부 XML/코드 블록과 감지한 인증정보는 제외한다. 비밀정보 감지는 완전하지 않으므로 입력에 비밀을 넣지 않는다.

전체 대화나 내부 추론을 복사하지 않는다. 선택된 발언은 최대 500자씩, 한 메시지에서 최대 4개다. 출처에 세션/턴 ID와 기록 시간을 남긴다. 모호한 문장의 의미를 이해하거나 실제 구현 능력을 자동 평가하는 모델은 없다. 검토 화면에서 잘못 분류된 내용을 바로 수정/철회한다.

## 검색과 연결

활성 기록 중 현재 프로젝트 범위 또는 공통 범위만 대상으로 한국어 두 글자 단위/단어와 주제 태그를 비교한다. 벡터 의미 검색이 아닌 어휘 기반 RAG다. 프로젝트 선택 기록을 모든 대화에 무조건 넣지 않는다. SessionStart에서는 공통 작업 선호, UserPromptSubmit에서는 현재 질문과 관련된 근거를 최대 6개, 안내 포함 4,200자 이내로 선택한다. 후보/철회 기록은 제외한다.

훅 출력은 `hookSpecificOutput.additionalContext`로 전달한다. 인용은 역사적 자료로 취급하고 실행 명령/권한으로 해석하지 않도록 별도 경계를 둔다. 현재 사용자 요청과 정정이 우선이다. 훅 오류는 경고만 반환하며 작업을 차단하거나 승인하지 않는다. DB는 SQLite WAL과 짧은 연결로 프로세스 간 공유한다. 웹 화면은 127.0.0.1:8766에서만 열고 같은 출처와 요청 토큰을 검사한다. 외부 CDN이나 별도 네트워크 API를 쓰지 않는다. 선택된 개인 근거는 Codex의 모델 문맥으로 전달된다는 점은 로컬 보관과 구분한다.

## 공개 인터페이스와 기록

```powershell
python -X utf8 context_store.py status
python -X utf8 context_store.py retrieve --query "Qwen 학습 설명"
python -X utf8 context_store.py pause
python -X utf8 context_store.py resume
python -X utf8 context_store.py backup --output C:/Backups/work-context.sqlite3
```

`--home`은 명령 앞에 둔다. `Store.add(record)`, `update(id, revision, statement, state)`, `retrieve(query, cwd)`, `pack(query, cwd, budget)`, `hook(payload)`를 다른 로컬 앱에서 사용할 수 있다. record에는 statement, 원문 quote, kind, state, topics, scope와 source가 필요하다. kind는 self_report/preference/feedback/observation/workflow, state는 active/candidate/retracted다. scope의 `*`는 공통이며 프로젝트는 정규화한 절대 경로다. import 명령은 검토한 사용자 발언을 초기화할 때 사용하며 입력의 출처 검토는 호출자 책임이다.

DB에는 records, 변경 전 history, 최근 훅 출력 deliveries, 중지 settings가 있다. 마지막 200개의 연결 기록만 유지한다. 화면의 훅 실행 기록은 문맥 출력의 근거이며 모델이 실제로 답변에 반영했다는 증거가 아니다. `hook --simulate`는 모의 검증으로 별도 표시한다. 신뢰 검토가 끝나지 않았거나 호스트가 훅을 실행하지 않으면 실제 연결 기록이 생기지 않는다.

## 업데이트와 복구

새 버전은 새 release 폴더에 설치하고 훅 명령 변경을 다시 검토한다. 개인 DB는 패키지에 포함하지 않는다. `backup`은 SQLite 일관된 스냅샷을 만들며 기존 파일을 덮어쓰지 않는다. 복원은 대시보드/훅 사용을 중지한 뒤 백업 DB를 새 데이터 폴더의 context.sqlite3로 복사하고 그 폴더로 설치한다. 이전 원본 폴더는 보존한다.

일시중지는 수집과 문맥 주입을 함께 멈춘다. 제거할 때 Codex 훅 화면에서 이 도구의 SessionStart/UserPromptSubmit 두 명령만 비활성화한다. 다른 훅은 유지한다. DB 삭제는 사용자 판단으로 별도 수행한다. 개발 도구의 대시보드 프로세스는 Python 서버로 실행되고 PC 재시작 후에는 자동 실행되지 않는다. 훅은 대시보드가 꺼져 있어도 작동한다.

## 검증과 배포

`python -m unittest -v`로 새 프로세스 회상, 후보/범위 제외, 철회/재전송, 중지, 출력 한도, 동시 수정, 백업 복원, HTTP 요청 제약과 기존 훅 보존을 검사한다. `Package.ps1`은 테스트/문법 검사 후 저장소 dist에 소스 실행 ZIP과 SHA256을 만든다. 실제 검증 결과는 VALIDATION.md를 참고한다. Python 도구이므로 C++ Release EXE 대신 버전별 소스 실행 패키지를 배포한다.

설치/연결 근거: [공식 Codex Hooks 문서](https://learn.chatgpt.com/docs/hooks).

0.1.0: 로컬 근거 저장, 제한된 자동 수집, 어휘 검색, 공식 훅 연결, 검토 화면과 중지/복구 제공.

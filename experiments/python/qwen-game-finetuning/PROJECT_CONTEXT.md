# C++ 프로젝트 코드 읽기

프로젝트 파일을 검색하고 필요한 코드 조각을 원본 Qwen에 전달해 설명을 생성한다. 모델 가중치를 학습하거나 소스 코드를 수정하지 않는다. 현재 기능은 고정된 검색/응답 흐름이며 모델이 스스로 도구를 반복 호출하는 에이전트는 아직 아니다.

## 연결과 질문

`data/project.example.json`을 `data/private/project.json`으로 복사하고 실제 `root`, 읽을 `source_dirs`와 제외할 `exclude` 패턴을 지정한다. 상대 root는 설정 파일의 위치 기준이다. `source_dirs`와 제외 패턴은 프로젝트 루트 기준이며 패턴의 경로 구분자는 `/`다. 설정 파일 대신 `--project C:/path/to/project --source-dir Engine --source-dir Client`도 가능하다.

```powershell
./Run.ps1 project-scan --project-config data/private/project.json --output runs/project-index-001.json
./Run.ps1 ask-project --project-config data/private/project.json --question-file data/private/question.txt --search Update_Engine --output runs/project-question-001
```

질문 파일은 UTF-8 텍스트다. 예를 들어 `CGameInstance::Update_Engine에서 Flush 호출은 Update와 Last_Update 사이 어디인가? 근거 줄 번호를 알려줘.`를 넣는다. `--search`에는 실제 함수/클래스/멤버 식별자를 넣으며 여러 번 지정할 수 있다. 생략하면 질문 속 영문 식별자를 사용한다. 한국어만 있는 질문은 검색어가 필요하다. 자연어 의미 검색, 함수 이름의 자동 추론은 제공하지 않는다.

`--file Engine/Private/GameInstance.cpp`로 특정 파일에 한정할 수 있다. 경로는 파일 목록에 기록된 상대 경로와 같아야 한다. `--prepare-only`는 검색 결과와 프롬프트만 만들고 모델을 실행하지 않는다. 이 모드도 토큰 수 계산을 위해 토크나이저가 필요하다. `project-scan`은 Python 표준 라이브러리만 사용한다.

## 실제 연결한 Mabinogi 프로젝트

이 PC의 `data/private/mabinogi.json`은 `C:/Users/user/Desktop/Code/01_Game_Client/Mabinogi-Project`를 가리킨다. `Engine/Public`, `Engine/Private`, `Client/Public`, `Client/Private` 네 폴더를 읽는다. 복사본인 `EngineSDK`, 셰이더/에셋, 빌드 설정 전체를 읽는 범위는 아니다.

```powershell
./Run.ps1 project-scan --project-config data/private/mabinogi.json --output runs/mabinogi-index-002.json
./Run.ps1 ask-project --project-config data/private/mabinogi.json --question-file data/private/mabinogi-update.txt --search Update_Engine --output runs/mabinogi-update-002
```

개인 경로 설정, 원본 발췌와 실제 질문/답변은 `data/private/`, `runs/`에 보관하며 Git/배포 ZIP에 포함하지 않는다. 패키지를 새 폴더에 풀면 예시 설정에서 자신의 프로젝트 경로를 다시 지정한다.

## 읽는 방식과 결과

1. 명령을 실행할 때마다 지정 폴더의 현재 파일을 읽는다. UTF-8, BOM이 있는 UTF-16과 CP949를 지원한다.
2. C/C++ 헤더/소스, HLSL/FX와 일부 빌드 파일 확장자만 읽는다. 숨김 폴더, 빌드 산출물, 일반적인 외부 라이브러리 폴더, 심볼릭 링크/정션과 루트 밖 경로는 제외한다. 파일당 1MiB를 넘거나 읽기/문자 인코딩에 실패하면 목록에 이유를 남긴다.
3. 식별자 일치와 파일명으로 후보를 찾는다. `::함수명(` 형태에 가점을 주지만 C++ 파서가 아니므로 실제 정의 여부를 보장하지 않는다. 한 조각은 최대 65줄이며 겹치는 조각을 제외하고 최대 6개를 실제 토큰 한도에 맞춰 선택한다.
4. 검색 결과에 상대 경로와 실제 줄 번호를 붙여 원본 모델에 전달한다. 예제 학습 어댑터는 적용하지 않는다. 코드에 적힌 명령은 지시가 아닌 참고 자료로 취급하도록 시스템 지침을 둔다.
5. 답변의 인용 경로와 줄 범위를 기계적으로 검사한다. 인용한 코드가 설명을 의미적으로 뒷받침하는지는 사람이 확인해야 한다.

| 파일 | 내용 |
|---|---|
| inventory.json | 읽은 파일 목록, SHA256, 인코딩, 줄 수와 건너뛴 파일 |
| sources.json | 모델에 전달한 코드 조각과 출처 |
| memories.json | 0.3.0부터 제공. 명시적으로 연결한 결정 기록이며 미연결 시 빈 목록 |
| messages.json / prompt.txt | 실제 입력 대화와 읽기 쉬운 프롬프트 |
| answer.md | 모델 응답. prepare-only 실행에는 없음 |
| run.json | 원본 모델 revision, 토큰 수, 상태, 생성 시간, GPU 메모리와 인용 범위 검사 |

출력 폴더는 읽는 프로젝트 밖에 지정해야 하며 기존 결과를 덮어쓰지 않는다. 실패한 실행은 `run.json`에 실패 내용을 남긴다. 코드는 로컬에서 처리하고 모델 API로 전송하지 않는다. Hugging Face에는 모델/토크나이저 파일 다운로드 요청이 발생할 수 있다.

## 문맥과 한계

프로젝트 질문의 기본 한도는 입력과 출력 합계 4,096토큰, 출력 최대 512토큰이다. `--context-tokens`는 2,048/4,096/8,192 중 선택하며 `--max-new-tokens`는 1~2,048이다. 이는 학습과 기존 `chat`의 1,024토큰 설정과 별개다. 8,192토큰 동작은 현재 별도로 검증하지 않았다. 메모리가 부족하면 문맥 한도를 줄이고 질문/파일 범위를 좁힌다.

검색 실패 시 근거 없이 모델에 질문하지 않고 멈춘다. 긴 함수는 조각 경계에서 잘릴 수 있고, 연관 함수나 호출자가 자동으로 모두 연결되지는 않는다. `ended_with_eos=false`는 출력이 한도에서 잘렸을 가능성을 나타낸다. `citations.ranges_valid`는 인용 범위 검사 결과이며 정답 판정이 아니다. 파일을 많이 읽었다는 사실은 모델이 전체 구조를 이해했음을 뜻하지 않는다.

## 모델과 에이전트 역할

하나의 모델을 여러 역할에서 재사용할 수 있다. 역할별로 지침, 문서, 사용할 도구와 결과 형식을 분리하고, 실제로 독립된 작업이 생길 때 에이전트를 나눈다. 모든 기획/디자인 분야마다 모델을 학습하거나 에이전트를 상시 실행할 필요는 없다.

현재는 코드 읽기 한 역할이다. 향후 게임 기획은 요구사항/규칙, 구현은 코드/빌드, 검증은 테스트/실행 결과처럼 책임과 인수 조건을 나눌 수 있다. 이미지나 음원 제작에 필요한 생성 모델과 에이전트의 역할 분리는 별개다. 같은 코드와 결정을 여러 역할이 공유해야 하므로 병렬화 자체가 정확도 향상을 보장하지 않는다.

0.3.0부터 `--memory-scope`로 같은 프로젝트의 과거 결정을 코드 질의에 함께 연결할 수 있다. 저장, 수정과 새 실행에서의 회상은 [결정 기억 문서](DECISION_MEMORY.md)를 따른다.

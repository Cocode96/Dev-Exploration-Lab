# 비대칭 리그 학습

현재 통합 버전은 0.2.1이다. 리그 학습 계약은 0.2.0에서 추가한 버전 1을 유지한다. 배포 ZIP은 빌드된 EXE/DLL을 포함하므로 아래 `build.cmd` 단계는 소스 체크아웃에만 적용한다.

기존 맵, 체력, 피해량, 이동 속도, 공격 FSM과 35초 종료 조건을 유지한다. 보스는 기존 알고리즘과 24관측/6행동을 사용한다. 플레이어는 별도의 DQN 32→64→64→18 정책이다. 보스 체크포인트를 플레이어 역할에 변환하지 않는다.

## 실행

실험 폴더에서 `build.cmd`, 처음 한 번 `setup-training.cmd`를 실행한다. `run.cmd`의 `TRAINING LAB`에서 `League training`이 기본 켜져 있다. `Episodes`는 보스 1판과 플레이어 1판으로 이루어진 **대전 쌍 수**다. 기존 단일 모드와 같은 수를 입력하면 학습 대전 수가 두 배이므로 에피소드 수만으로 효율을 비교하지 않는다. `League opponent pool`에서 저장 주기, 선택 풀 크기, 보스의 규칙 플레이어 대전 비율을 설정한다.

```powershell
# 짧은 재현 검증. 실제 성능을 위한 장시간 학습은 별도로 결정한다.
.\.venv\Scripts\python.exe training\train.py --training league --mode DQN --episodes 8 --eval-every 4 --eval-games 2 --snapshot-every 2 --seed 42 --run runs/league-dqn-42

# 과거 보스 정책을 유지하며 리그 시작. .pt만 역할/계약 검증 후 가져온다.
.\.venv\Scripts\python.exe training\train.py --training league --mode QTABLE --resume runs/my-rookie-run/latest.pt --boss-snapshot runs/my-rookie-run/best.pt --episodes 8 --run runs/league-from-rookie

# 두 역할의 최신 정책과 과거 풀을 새 폴더로 복원한다. 이전 실행은 수정하지 않는다.
.\.venv\Scripts\python.exe training\train.py --training league --mode DQN --league-resume runs/league-dqn-42 --episodes 8 --run runs/league-dqn-42-next

# validation과 다른 시드로 모든 저장 플레이어와 규칙 봇을 평가한다.
.\.venv\Scripts\python.exe training\evaluate_league.py runs/league-dqn-42 --checkpoint latest --games 20 --seed 2000000

# 이전 단일 상대 모드와 비교. 별도 이름으로 기존 체크포인트를 보존한다.
.\.venv\Scripts\python.exe training\train.py --training single --mode DQN --bot 1 --episodes 8 --seed 42 --run runs/single-dqn-42
.\.venv\Scripts\python.exe -m unittest discover -s training -p "test_*.py" -v
```

`--resume`은 보스만 복원하고 새 플레이어를 초기화한다. `--league-resume`은 두 역할과 이력을 복원한다. GUI에서 리그 run을 선택해 Resume하면 전체 리그 재개를 사용한다. 옛 run을 선택하면 단일 모드가 선택되므로 리그로 전환하려면 체크박스를 다시 켠다. `--boss-snapshot`은 여러 번 지정할 수 있다. 이전 `.nn`/`.qtable`은 기존 게임에서 계속 사용할 수 있지만 리그 이력으로 가져올 때는 학습용 `.pt`를 사용한다.

## 상대 풀과 갱신

1. 시작 시 두 역할의 정책을 동결한다. 새 플레이어는 아직 학습하지 않은 초기 정책이다. 옛 보스만 재개하더라도 학습된 과거 플레이어가 자동으로 생기는 것은 아니다.
2. 보스 대전은 기본 확률 50%로 Rookie/Rusher/Kiter/Legacy 중 균등 선택, 나머지 50%로 동결 플레이어 정책을 선택한다. Target은 학습 풀에서 제외하고 독립 평가에 포함한다. `--rule-probability`는 0 이상 1 미만으로 제한한다.
3. 플레이어 대전은 25% 규칙 보스, 75% 동결 보스 정책이다. 학습된 정책끼리 대전하는 경로가 있으므로 규칙 봇 랜덤 선택만 하는 방식이 아니다.
4. 동결 상대를 고를 때 50% 최신 정책, 50% 최근 이력에서 균등 선택한다. 기본 역할별 최근 8개가 선택 대상이다. 현재 학습 중인 정책을 상대에 직접 공유하지 않는다.
5. 기본 25쌍마다 두 역할을 새 스냅샷으로 보존한다. 마지막 대전 쌍과 중지 시의 마지막 갱신도 보존한다. PPO는 스냅샷 전에 rollout을 소비한다. 오래된 파일은 삭제하지 않으며 메모리 추론 캐시는 선택 대상 크기로 제한한다.

`league/manifest.json`은 역할, 저장 에피소드, 갱신 수, 출처, SHA256을 기록한다. 역할/관측/행동 계약과 checksum이 다르면 로드를 거부한다. `boss-*.pt`와 `player-*.pt` 파일은 생성 후 덮어쓰지 않는다. 새 스냅샷/재개는 새 파일과 새 실행 폴더를 사용한다. 이미 존재하는 run의 재사용은 거부한다.

`matches.jsonl`에서 각 대전의 학습 역할, 동결 상대 ID 또는 규칙 상대, seed, 보상과 승패를 확인한다. 플레이어 손실과 갱신 수도 기록한다. `provenance.json`은 NumPy/PyTorch 버전과 실험 코드/DLL의 SHA256을 보존한다. `player-latest.pt`는 플레이어의 옵티마이저까지 저장한다. `best.pt`, `latest.pt`, `.nn`/`.qtable`은 여전히 보스용이다.

## 역할과 제어 계약

보스의 FSM 전이는 그대로다. 추가 DLL 인터페이스는 최대 6프레임(60Hz에서 0.1초)을 실행하며 보스가 다음 행동을 결정할 때 일찍 반환한다. 보스 학습 전이는 여러 반환을 합쳐 기존 FSM 행동 1개에 대응한다. 플레이어는 각 반환에서 입력을 고르고 이동/회피를 유지한다. 규칙 상대는 기존과 같이 매 프레임 `botInput()`을 호출한다. 기존 `arena_version=1`과 `arena_step`은 변경하지 않고 별도의 `arena_league_version=1` 계약을 추가했다.

플레이어 행동은 정지/8방향 이동 × 회피 여부의 18개다. 회피 쿨다운 중에는 회피 행동을 마스크한다. 보스를 자동 조준하고 정상 플레이어 사격 간격 0.24초로 계속 사격한다. 이동/회피는 학습하지만 조준 오차와 사격 여부는 학습하지 않는다. 플레이어의 HP, 속도와 회피 판정은 실제 게임 코드 그대로다.

플레이어 관측은 기존 위치, HP, 쿨다운 등 24개를 재사용하되 최근접 탄환을 적 탄환 기준으로, 기둥 거리를 플레이어 기준으로 바꾼다. 추가 8개는 FSM 단계 one-hot 5개, 공격 조준 벡터 2개, 단계 잔여 시간 1개다. 보스의 관측/행동 차원은 기존 체크포인트와 호환된다. 플레이어는 보스 보상의 음수를 사용한다. 종료의 승패와 피해는 두 역할에 반대로 반영되고 시간 항은 플레이어의 생존에 작은 양의 보상이 된다.

## 평가와 한계

validation은 고정 시드 1000000부터 Rookie/Rusher/Kiter/Legacy와 **실행 시작 시의 고정 플레이어 정책**을 사용한다. `eval-games`는 상대당 판 수다. `best`는 이 고정 5상대 평균 승률, 동률이면 평균 보상으로 선택한다. 초기 플레이어가 미학습 정책이면 이 검증 상대도 미학습 정책이다. 풀 확장 때문에 best 기준이 매번 바뀌지 않도록 고정했다. 초기 플레이어 파일은 캐시에서 빠져도 validation 참조와 디스크에 유지된다.

`league-evaluation.jsonl`에는 고정 validation과 현재 플레이어 풀의 평가를 구분해 기록한다. 현재 풀 평가는 상대 구성이 변하므로 시점 간 숫자를 동일 조건 성능으로 해석하지 않는다. `evaluate_league.py`는 모든 보존 플레이어와 5개 규칙 상대를 별도 시드에서 평가한다. 평가 중 탐색/갱신을 끄고 학습용 난수 상태를 보존한다. GUI 곡선은 고정 validation이며 `Training opponent` 선택이나 기존 단일 모드 승률과 바로 비교하지 않는다.

이 구현은 소규모 교대 리그이며 PFSP, Elo, 자동 난도 승급이나 exploiters는 없다. 새 상대의 초기 품질, 행동 이산화와 자동 조준, 부분 관측, 제한된 스냅샷 선택 창은 남은 한계다. GUI는 보스 모델을 로드해 사람이 싸우는 흐름을 유지한다. 학습 플레이어의 GUI 관전 로드는 포함하지 않는다. 사람 상대 움직임/성능 개선이나 수렴은 장기 다중 seed 학습과 실제 플레이로 별도 검증해야 한다.

재개는 학습 정책/옵티마이저와 과거 풀을 복원한다. replay, 진행 중 rollout, 전투, 난수 상태는 새로 수집하므로 중단 직전의 비트 단위 재개는 아니다. 서로 다른 run의 `best`는 초기 validation 플레이어가 다를 수 있으므로 같은 고정 교차 평가 상대를 사용해야 한다.

## 로컬 릴리즈

이 과거 실험 브랜치에는 실험 전용 VERSION/패키징 스크립트가 없었다. 0.2.0은 리그 기능을 식별하는 첫 명시적 로컬 패키지 버전이다. 저장소의 다른 실험과 같이 Release 빌드 뒤 버전별 폴더와 ZIP을 생성한다.

```powershell
.\Package.ps1
```

현재 `packages/Containment-0.2.1.zip`에는 EXE, DLL, MSVC 런타임, Python 학습 스크립트, 사용 문서, 파일 해시 manifest와 ImGui 라이선스를 넣는다. 기존 패키지는 덮어쓰지 않는다. 새 환경의 학습에는 uv와 `setup-training.cmd`, DX11 실행 환경이 필요하다. `.venv`, 사용자의 체크포인트와 학습 run은 패키지에 넣지 않는다. 같은 내용이 Windows 통합 패키지 1.1.0에도 포함되며, 원격 업로드와 공개 배포는 별도 단계다.

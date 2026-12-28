# 입력 기록과 재생 모듈 안내

시드와 틱별 입력만 저장하고, 화면 FPS가 달라도 같은 상태를 다시 만드는 작은 C++20 코어다. 원본은 [InputReplayLab의 Experiment.h/.cpp](../../../experiments/cpp/game-loop/input-replay/README.md)에 있으며 이 문서로 복사하지 않는다.

## 붙이는 방법

1. `Experiment.h`와 `Experiment.cpp`를 프로젝트에 넣는다. C++20 표준 라이브러리만 쓴다.
2. 데모용 `State`와 `tick`을 게임의 상태와 한 틱 갱신 함수로 바꾼다. 입력이 다르면 `checksum`, `encode`, `decode`도 맞춘다.
3. 매 틱의 입력을 `Recording`에 쌓아 `encode`로 저장한다. `decode`한 값을 `replay`로 재생하고 `first_difference`로 비교한다. -1이면 모든 틱이 같다.

그대로 컴파일되는 최소 예제는 [input-replay-attach](../../../tools/lab-console/samples/input-replay-attach/main.cpp)다.

## 확인한 범위

| 상태 | 근거 |
|---|---|
| 빌드됨 | 모듈 파일을 고치지 않고 별도 콘솔 프로그램으로 Release 빌드 |
| 자동 검사 통과 | 앱의 80번 틱별 비교와 손상 파일 거부, 별도 예제의 파일 저장, 재생과 최초 차이 100틱 확인 |
| 사람 확인 | [Lab Console](../../../tools/lab-console/README.md)에서 직접 남긴다. 이 문서에는 미리 적지 않는다 |

다른 컴파일러와 PC, 부동소수점 물리, Unity와 Unreal 적용은 확인하지 않았다. 입력 장치 수집과 네트워크 동기화는 포함하지 않는다. 한 기록은 6000틱까지다.

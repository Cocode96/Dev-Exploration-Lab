# WB-OIT Mode Recommender Baseline

원본 Discussion: [기존 WB-OIT 프리셋으로 효과에 맞는 Weight 모드를 추천할 수 있을까?](https://github.com/Cocode96/Dev-Exploration-Lab/discussions/19)

기존 EffectPresets에서 추출한 효과 메타데이터만으로 제작자가 선택한 WB-OIT 모드를 재현할 수 있는지 확인하는 첫 기준 실험이다.

## 첫 질문

효과 종류, 프리셋 종류, 색상과 밝기를 입력했을 때 로지스틱 회귀가 `DepthMode`의 `None`과 `Exp`를 분류할 수 있는가?

이 모델이 맞히는 것은 기존 제작자의 선택이다. 렌더링 결과가 시각적으로 가장 좋은지를 직접 판단하지 않는다.

## 입력과 정답

입력 특성은 다음과 같다.

- 범주형: `preset_type`, `category`, `color_family`, `brightness`, `color_status`
- 수치형: `color_r`, `color_g`, `color_b`, `color_source_count`, `default_color_count`

기본 정답은 `depth_mode`다. 다음 열은 정답을 직접 드러내므로 입력에서 제외하고 코드에서도 누수 여부를 검사한다.

- `depth_mode`
- `depth_formula`
- `mode_pair`
- `k_depth`

`category`는 파일명과 메타데이터 키워드로 만든 휴리스틱이므로 진짜 효과 의미 라벨로 취급하면 안 된다.

## 실행

Python과 [uv](https://docs.astral.sh/uv/)가 필요하다.

```powershell
cd experiments/python/wboit-mode-recommender
uv sync --dev
uv run pytest
uv run python train.py `
  --input "C:\path\to\wb_oit_presets.csv" `
  --output "results\grouped-depth-mode"
```

원본 정제 CSV는 [AX_Study WB-OIT 분석](https://github.com/Cocode96/AX_Study/tree/main/02_PYTHON/wb_oit_analysis)에 있다.

## 평가

기본 실행은 프리셋 이름 끝의 숫자 접미사를 제외한 이름을 그룹으로 사용한다. 같은 계열의 변형 프리셋을 학습과 테스트 중 한쪽에만 배치해 유사 샘플 누수를 줄인다. `--split-strategy stratified`를 지정하면 클래스 비율을 유지하는 일반 랜덤 분할 결과와 비교할 수 있다.

로지스틱 회귀는 다음 기준과 비교한다.

- `DummyClassifier`: 학습 데이터에서 가장 많은 클래스만 예측
- 정확도
- balanced accuracy
- macro F1
- ROC-AUC
- 혼동행렬
- 학습 세트 내부 5겹 교차 검증

결과는 지정한 출력 폴더에 저장한다.

```text
results/grouped-depth-mode/
├── metrics.json
├── logistic_coefficients.csv
└── SUMMARY.md
```

## 첫 실행 결과

544개 프리셋에서 `DepthMode` 0은 261개, 1은 283개였다.

| 평가 | Dummy balanced accuracy | Logistic balanced accuracy | Logistic macro F1 | Logistic ROC-AUC |
|---|---:|---:|---:|---:|
| 일반 랜덤 테스트 | 0.500 | 0.613 | 0.613 | 0.655 |
| 유사 프리셋 그룹 테스트 | 0.500 | 0.476 | 0.475 | 0.464 |

5겹 교차 검증 balanced accuracy 평균은 일반 랜덤 분할에서 `0.544 ± 0.027`, 그룹 분할에서 `0.538 ± 0.047`이었다.

랜덤 테스트 한 번에서는 기준 모델보다 좋아 보였지만 유사 프리셋을 분리하자 성능이 기준 이하로 내려갔다. 현재 색상과 파일명 기반 특징만으로는 보지 못한 이펙트 계열의 `DepthMode`를 안정적으로 추천하기 어렵다. 파티클 수, 블렌드 모드, 텍스처 알파 분포와 깊이 복잡도처럼 실제 렌더링 선택과 가까운 특징이 더 필요하다는 것이 첫 결과다.

## 현재 한계

- 기존 선택을 흉내 내는 모델이지 시각적 품질을 평가하는 모델이 아니다.
- 파일명 기반 분류가 입력에 포함되어 있다.
- 숫자 접미사 기반 그룹 규칙이 실제 효과 ID를 완전히 표현하지 못할 수 있다.
- 파티클 수, 텍스처 알파 분포, 깊이 복잡도, 오버드로우, GPU 시간이 없다.

숫자 접미사를 제거하는 현재 그룹 규칙도 휴리스틱이다. 향후 원본 프리셋의 명시적인 효과 ID와 실제 렌더링 평가 라벨을 추가한다.

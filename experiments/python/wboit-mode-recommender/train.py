from __future__ import annotations

import argparse
import json
from pathlib import Path
from typing import Any

import pandas as pd
from sklearn.compose import ColumnTransformer
from sklearn.dummy import DummyClassifier
from sklearn.impute import SimpleImputer
from sklearn.linear_model import LogisticRegression
from sklearn.metrics import (
    accuracy_score,
    balanced_accuracy_score,
    classification_report,
    confusion_matrix,
    f1_score,
    roc_auc_score,
)
from sklearn.model_selection import (
    GroupShuffleSplit,
    StratifiedGroupKFold,
    StratifiedKFold,
    cross_validate,
    train_test_split,
)
from sklearn.pipeline import Pipeline
from sklearn.preprocessing import OneHotEncoder, StandardScaler


CATEGORICAL_FEATURES = [
    "preset_type",
    "category",
    "color_family",
    "brightness",
    "color_status",
]

NUMERIC_FEATURES = [
    "color_r",
    "color_g",
    "color_b",
    "color_source_count",
    "default_color_count",
]

LEAKAGE_COLUMNS = {
    "depth_mode": {"depth_mode", "depth_formula", "mode_pair", "k_depth"},
    "alpha_mode": {"alpha_mode", "alpha_formula", "mode_pair", "k_alpha", "p_alpha"},
}


def parse_args() -> argparse.Namespace:
    parser = argparse.ArgumentParser(
        description="Train a leakage-checked logistic-regression baseline for WB-OIT modes."
    )
    parser.add_argument("--input", required=True, help="Input CSV path or HTTPS URL")
    parser.add_argument("--output", type=Path, default=Path("results/depth-mode"))
    parser.add_argument(
        "--target",
        choices=sorted(LEAKAGE_COLUMNS),
        default="depth_mode",
    )
    parser.add_argument("--test-size", type=float, default=0.2)
    parser.add_argument("--random-state", type=int, default=42)
    parser.add_argument("--cv-folds", type=int, default=5)
    parser.add_argument(
        "--split-strategy",
        choices=["grouped", "stratified"],
        default="grouped",
        help="Keep numeric-suffix variants together or use a random stratified split.",
    )
    return parser.parse_args()


def selected_features(target: str) -> tuple[list[str], list[str]]:
    if target not in LEAKAGE_COLUMNS:
        raise ValueError(f"Unsupported target: {target}")

    categorical = list(CATEGORICAL_FEATURES)
    numeric = list(NUMERIC_FEATURES)
    selected = set(categorical + numeric)
    leaked = selected & LEAKAGE_COLUMNS[target]
    if leaked:
        raise ValueError(f"Target leakage columns selected: {sorted(leaked)}")
    return categorical, numeric


def validate_frame(frame: pd.DataFrame, target: str) -> None:
    categorical, numeric = selected_features(target)
    required = set(categorical + numeric + [target])
    missing = sorted(required - set(frame.columns))
    if missing:
        raise ValueError(f"Missing required columns: {missing}")

    class_counts = frame[target].value_counts(dropna=False)
    if frame[target].isna().any():
        raise ValueError(f"Target column contains missing values: {target}")
    if len(class_counts) != 2:
        raise ValueError(
            f"This baseline expects a binary target, got {class_counts.to_dict()}"
        )


def preset_groups(frame: pd.DataFrame) -> pd.Series:
    if "preset_name" not in frame.columns:
        raise ValueError("Grouped splitting requires the preset_name column")
    return frame["preset_name"].astype(str).str.replace(
        r"(?:_[0-9]+)+$",
        "",
        regex=True,
    )


def build_preprocessor(
    categorical_features: list[str], numeric_features: list[str]
) -> ColumnTransformer:
    categorical_pipeline = Pipeline(
        steps=[
            ("imputer", SimpleImputer(strategy="most_frequent")),
            (
                "onehot",
                OneHotEncoder(handle_unknown="ignore", sparse_output=False),
            ),
        ]
    )
    numeric_pipeline = Pipeline(
        steps=[
            ("imputer", SimpleImputer(strategy="median")),
            ("scaler", StandardScaler()),
        ]
    )
    return ColumnTransformer(
        transformers=[
            ("categorical", categorical_pipeline, categorical_features),
            ("numeric", numeric_pipeline, numeric_features),
        ]
    )


def build_pipeline(model: Any, target: str) -> Pipeline:
    categorical, numeric = selected_features(target)
    return Pipeline(
        steps=[
            ("preprocessor", build_preprocessor(categorical, numeric)),
            ("classifier", model),
        ]
    )


def evaluate_model(pipeline: Pipeline, x_test: pd.DataFrame, y_test: pd.Series) -> dict[str, Any]:
    prediction = pipeline.predict(x_test)
    probability = pipeline.predict_proba(x_test)[:, 1]
    labels = sorted(int(value) for value in y_test.unique())
    return {
        "accuracy": float(accuracy_score(y_test, prediction)),
        "balanced_accuracy": float(balanced_accuracy_score(y_test, prediction)),
        "f1_macro": float(f1_score(y_test, prediction, average="macro")),
        "roc_auc": float(roc_auc_score(y_test, probability)),
        "confusion_matrix": confusion_matrix(y_test, prediction, labels=labels).tolist(),
        "classification_report": classification_report(
            y_test,
            prediction,
            labels=labels,
            output_dict=True,
            zero_division=0,
        ),
    }


def cross_validation_metrics(
    pipeline: Pipeline,
    x_train: pd.DataFrame,
    y_train: pd.Series,
    folds: int,
    random_state: int,
    groups: pd.Series | None = None,
) -> dict[str, dict[str, float]]:
    if groups is None:
        splitter = StratifiedKFold(
            n_splits=folds,
            shuffle=True,
            random_state=random_state,
        )
    else:
        splitter = StratifiedGroupKFold(
            n_splits=folds,
            shuffle=True,
            random_state=random_state,
        )
    scores = cross_validate(
        pipeline,
        x_train,
        y_train,
        groups=groups,
        cv=splitter,
        scoring={
            "accuracy": "accuracy",
            "balanced_accuracy": "balanced_accuracy",
            "f1_macro": "f1_macro",
            "roc_auc": "roc_auc",
        },
    )
    summary: dict[str, dict[str, float]] = {}
    for metric in ("accuracy", "balanced_accuracy", "f1_macro", "roc_auc"):
        values = scores[f"test_{metric}"]
        summary[metric] = {
            "mean": float(values.mean()),
            "std": float(values.std()),
        }
    return summary


def save_coefficients(pipeline: Pipeline, output_path: Path) -> None:
    preprocessor = pipeline.named_steps["preprocessor"]
    classifier = pipeline.named_steps["classifier"]
    features = preprocessor.get_feature_names_out()
    coefficients = classifier.coef_[0]
    table = pd.DataFrame(
        {
            "feature": features,
            "coefficient": coefficients,
            "absolute_coefficient": abs(coefficients),
        }
    ).sort_values("absolute_coefficient", ascending=False)
    table.to_csv(output_path, index=False, encoding="utf-8-sig")


def write_summary(
    path: Path,
    target: str,
    row_count: int,
    class_counts: dict[str, int],
    split_strategy: str,
    split_details: dict[str, Any],
    dummy_metrics: dict[str, Any],
    logistic_metrics: dict[str, Any],
    cv_metrics: dict[str, dict[str, float]],
) -> None:
    delta = logistic_metrics["balanced_accuracy"] - dummy_metrics["balanced_accuracy"]
    split_note = (
        "Numeric-suffix grouping is a naming heuristic, not an explicit effect ID."
        if split_strategy == "grouped"
        else "Related preset variants may occur in both train and test splits."
    )
    lines = [
        f"# WB-OIT {target} baseline result",
        "",
        f"- Rows: {row_count}",
        f"- Class counts: {class_counts}",
        f"- Split strategy: {split_strategy}",
        f"- Split details: {split_details}",
        f"- Dummy balanced accuracy: {dummy_metrics['balanced_accuracy']:.4f}",
        f"- Logistic balanced accuracy: {logistic_metrics['balanced_accuracy']:.4f}",
        f"- Balanced accuracy improvement: {delta:+.4f}",
        f"- Logistic macro F1: {logistic_metrics['f1_macro']:.4f}",
        f"- Logistic ROC-AUC: {logistic_metrics['roc_auc']:.4f}",
        "",
        "## Cross-validation on training split",
        "",
    ]
    for metric, values in cv_metrics.items():
        lines.append(f"- {metric}: {values['mean']:.4f} +/- {values['std']:.4f}")
    lines.extend(
        [
            "",
            "This baseline reproduces existing author choices. It does not prove that the",
            "predicted mode is visually optimal.",
            "Category labels are filename heuristics.",
            split_note,
        ]
    )
    path.write_text("\n".join(lines) + "\n", encoding="utf-8")


def run_experiment(args: argparse.Namespace) -> dict[str, Any]:
    frame = pd.read_csv(args.input)
    validate_frame(frame, args.target)
    categorical, numeric = selected_features(args.target)
    feature_columns = categorical + numeric

    x = frame[feature_columns].copy()
    y = frame[args.target].astype(int)
    all_groups: pd.Series | None = None
    train_groups: pd.Series | None = None
    split_details: dict[str, Any]
    if args.split_strategy == "grouped":
        all_groups = preset_groups(frame)
        splitter = GroupShuffleSplit(
            n_splits=1,
            test_size=args.test_size,
            random_state=args.random_state,
        )
        train_index, test_index = next(splitter.split(x, y, groups=all_groups))
        x_train, x_test = x.iloc[train_index], x.iloc[test_index]
        y_train, y_test = y.iloc[train_index], y.iloc[test_index]
        train_groups = all_groups.iloc[train_index]
        test_groups = all_groups.iloc[test_index]
        split_details = {
            "total_groups": int(all_groups.nunique()),
            "train_groups": int(train_groups.nunique()),
            "test_groups": int(test_groups.nunique()),
            "shared_groups": int(
                len(set(train_groups.tolist()) & set(test_groups.tolist()))
            ),
        }
    else:
        x_train, x_test, y_train, y_test = train_test_split(
            x,
            y,
            test_size=args.test_size,
            random_state=args.random_state,
            stratify=y,
        )
        split_details = {"stratified_by": args.target}

    dummy = build_pipeline(DummyClassifier(strategy="most_frequent"), args.target)
    logistic = build_pipeline(
        LogisticRegression(
            class_weight="balanced",
            max_iter=2_000,
            random_state=args.random_state,
        ),
        args.target,
    )

    dummy.fit(x_train, y_train)
    dummy_metrics = evaluate_model(dummy, x_test, y_test)
    cv_metrics = cross_validation_metrics(
        logistic,
        x_train,
        y_train,
        folds=args.cv_folds,
        random_state=args.random_state,
        groups=train_groups,
    )
    logistic.fit(x_train, y_train)
    logistic_metrics = evaluate_model(logistic, x_test, y_test)

    class_counts = {str(key): int(value) for key, value in y.value_counts().sort_index().items()}
    split_limitation = (
        "Preset grouping is a numeric-suffix naming heuristic, not an explicit effect ID."
        if args.split_strategy == "grouped"
        else "Related preset variants can appear in both train and test splits."
    )
    result = {
        "target": args.target,
        "row_count": len(frame),
        "features": feature_columns,
        "excluded_leakage_columns": sorted(LEAKAGE_COLUMNS[args.target]),
        "class_counts": class_counts,
        "split": {
            "strategy": args.split_strategy,
            "train_rows": len(x_train),
            "test_rows": len(x_test),
            "test_size": args.test_size,
            "random_state": args.random_state,
            **split_details,
        },
        "dummy_test": dummy_metrics,
        "logistic_test": logistic_metrics,
        "logistic_cross_validation": cv_metrics,
        "limitations": [
            "The model reproduces existing author choices, not visual quality.",
            "The category column is a filename and metadata heuristic.",
            split_limitation,
        ],
    }

    args.output.mkdir(parents=True, exist_ok=True)
    (args.output / "metrics.json").write_text(
        json.dumps(result, ensure_ascii=False, indent=2) + "\n",
        encoding="utf-8",
    )
    save_coefficients(logistic, args.output / "logistic_coefficients.csv")
    write_summary(
        args.output / "SUMMARY.md",
        args.target,
        len(frame),
        class_counts,
        args.split_strategy,
        split_details,
        dummy_metrics,
        logistic_metrics,
        cv_metrics,
    )
    return result


def main() -> None:
    args = parse_args()
    result = run_experiment(args)
    print(json.dumps(result, ensure_ascii=False, indent=2))


if __name__ == "__main__":
    main()

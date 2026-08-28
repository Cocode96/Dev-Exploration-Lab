from __future__ import annotations

import sys
from pathlib import Path

import pandas as pd
import pytest


PROJECT_ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(PROJECT_ROOT))

from train import LEAKAGE_COLUMNS, preset_groups, selected_features, validate_frame


def make_frame() -> pd.DataFrame:
    return pd.DataFrame(
        {
            "preset_type": ["mesh", "particle"],
            "category": ["fire", "ice"],
            "color_family": ["warm", "cool"],
            "brightness": ["bright", "dark"],
            "color_status": ["custom_json", "engine_default_or_texture"],
            "color_r": [1.0, None],
            "color_g": [0.2, None],
            "color_b": [0.1, None],
            "color_source_count": [2, 0],
            "default_color_count": [1, 4],
            "depth_mode": [1, 0],
            "alpha_mode": [0, 1],
        }
    )


@pytest.mark.parametrize("target", ["depth_mode", "alpha_mode"])
def test_selected_features_exclude_known_leakage(target: str) -> None:
    categorical, numeric = selected_features(target)
    selected = set(categorical + numeric)
    assert selected.isdisjoint(LEAKAGE_COLUMNS[target])


def test_validate_frame_accepts_binary_depth_target() -> None:
    validate_frame(make_frame(), "depth_mode")


def test_validate_frame_rejects_missing_feature() -> None:
    frame = make_frame().drop(columns="category")
    with pytest.raises(ValueError, match="Missing required columns"):
        validate_frame(frame, "depth_mode")


def test_validate_frame_rejects_non_binary_target() -> None:
    frame = pd.concat([make_frame(), make_frame().iloc[[0]]], ignore_index=True)
    frame.loc[2, "depth_mode"] = 2
    with pytest.raises(ValueError, match="binary target"):
        validate_frame(frame, "depth_mode")


def test_preset_groups_keep_numeric_suffix_variants_together() -> None:
    frame = pd.DataFrame(
        {
            "preset_name": [
                "MeshPreset_BardMelodyShock1_0",
                "MeshPreset_BardMelodyShock1_1",
                "MeshPreset_Other0_0",
            ]
        }
    )
    groups = preset_groups(frame)
    assert groups.tolist() == [
        "MeshPreset_BardMelodyShock1",
        "MeshPreset_BardMelodyShock1",
        "MeshPreset_Other0",
    ]

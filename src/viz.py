"""Visualization helpers — heatmap overlay and side-by-side comparison."""

from __future__ import annotations

from pathlib import Path

import cv2
import matplotlib.pyplot as plt
import numpy as np


def normalize_score(score: np.ndarray) -> np.ndarray:
    s = score.astype(np.float32)
    lo, hi = float(s.min()), float(s.max())
    if hi - lo < 1e-9:
        return np.zeros_like(s, dtype=np.uint8)
    out = (s - lo) / (hi - lo) * 255.0
    return out.astype(np.uint8)


def heatmap_overlay(image: np.ndarray, score: np.ndarray, alpha: float = 0.5) -> np.ndarray:
    if image.ndim == 2:
        bgr = cv2.cvtColor(image, cv2.COLOR_GRAY2BGR)
    else:
        bgr = image.copy()
    score_u8 = normalize_score(score)
    if score_u8.shape != bgr.shape[:2]:
        score_u8 = cv2.resize(score_u8, (bgr.shape[1], bgr.shape[0]))
    heat = cv2.applyColorMap(score_u8, cv2.COLORMAP_JET)
    return cv2.addWeighted(bgr, 1 - alpha, heat, alpha, 0)


def save_comparison(
    out_path: str | Path,
    image: np.ndarray,
    gt_mask: np.ndarray | None,
    classical_score: np.ndarray | None,
    padim_score: np.ndarray | None,
    title: str = "",
):
    cols = [("Input", image, "gray")]
    if gt_mask is not None:
        cols.append(("GT Mask", gt_mask, "gray"))
    if classical_score is not None:
        cols.append(("Classical", normalize_score(classical_score), "jet"))
    if padim_score is not None:
        cols.append(("PaDiM", normalize_score(padim_score), "jet"))

    fig, axes = plt.subplots(1, len(cols), figsize=(4 * len(cols), 4))
    if len(cols) == 1:
        axes = [axes]
    for ax, (name, arr, cmap) in zip(axes, cols):
        ax.imshow(arr, cmap=cmap)
        ax.set_title(name)
        ax.axis("off")
    if title:
        fig.suptitle(title)
    fig.tight_layout()
    Path(out_path).parent.mkdir(parents=True, exist_ok=True)
    fig.savefig(out_path, dpi=120, bbox_inches="tight")
    plt.close(fig)

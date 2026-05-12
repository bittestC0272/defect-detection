"""Evaluation metrics for industrial defect detection.

Includes pixel-level and image-level AUROC, timing, and the
*overkill rate* (FPR at 100% recall) which is the most actionable
metric in production AOI lines.
"""

from __future__ import annotations

import time
from dataclasses import dataclass

import numpy as np
from sklearn.metrics import roc_auc_score, roc_curve


@dataclass
class EvalResult:
    pixel_auroc: float
    image_auroc: float
    avg_time_ms: float
    overkill_rate: float
    n_good: int
    n_bad: int

    def as_dict(self) -> dict:
        return {
            "pixel_auroc": float(self.pixel_auroc),
            "image_auroc": float(self.image_auroc),
            "avg_time_ms": float(self.avg_time_ms),
            "overkill_rate": float(self.overkill_rate),
            "n_good": self.n_good,
            "n_bad": self.n_bad,
        }

    def markdown_row(self, method_name: str) -> str:
        return (
            f"| {method_name} "
            f"| {self.pixel_auroc:.3f} "
            f"| {self.image_auroc:.3f} "
            f"| {self.avg_time_ms:.1f} "
            f"| {self.overkill_rate:.3f} |"
        )


def pixel_auroc(score_maps: list[np.ndarray], gt_masks: list[np.ndarray | None]) -> float:
    """Pixel-level AUROC across all defect images that have a ground-truth mask."""
    scores = []
    labels = []
    for score, mask in zip(score_maps, gt_masks):
        if mask is None:
            continue
        scores.append(score.ravel())
        labels.append((mask > 127).astype(np.uint8).ravel())
    if not scores:
        return float("nan")
    s = np.concatenate(scores)
    y = np.concatenate(labels)
    if y.max() == 0 or y.min() == 1:
        return float("nan")
    return float(roc_auc_score(y, s))


def image_auroc(image_scores: list[float], labels: list[int]) -> float:
    y = np.asarray(labels)
    s = np.asarray(image_scores)
    if y.max() == 0 or y.min() == 1:
        return float("nan")
    return float(roc_auc_score(y, s))


def overkill_at_full_recall(image_scores: list[float], labels: list[int]) -> float:
    """False positive rate at the operating point that captures all defects.

    In production this is what determines how many good products you scrap.
    """
    y = np.asarray(labels)
    s = np.asarray(image_scores)
    if (y == 1).sum() == 0 or (y == 0).sum() == 0:
        return float("nan")
    fpr, tpr, _ = roc_curve(y, s)
    full_recall_idx = np.argmax(tpr >= 1.0)
    return float(fpr[full_recall_idx])


class Timer:
    """Simple wall-clock timer with warmup."""

    def __init__(self, warmup: int = 3):
        self.warmup = warmup
        self.samples_ms: list[float] = []
        self._count = 0

    def measure(self, fn, *args, **kwargs):
        start = time.perf_counter()
        out = fn(*args, **kwargs)
        elapsed_ms = (time.perf_counter() - start) * 1000
        self._count += 1
        if self._count > self.warmup:
            self.samples_ms.append(elapsed_ms)
        return out

    @property
    def avg_ms(self) -> float:
        if not self.samples_ms:
            return float("nan")
        return float(np.mean(self.samples_ms))

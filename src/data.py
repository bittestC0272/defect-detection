"""Dataset loaders and synthetic data generator.

Supports:
- MVTec AD dataset (industry standard for anomaly detection benchmarks)
- Synthetic defect generator (for quick verification without 5GB download)
- Line-scan simulation mode (vertical scan accumulation)
"""

from __future__ import annotations

from dataclasses import dataclass
from pathlib import Path
from typing import Iterator

import cv2
import numpy as np


@dataclass
class Sample:
    image: np.ndarray          # HxW or HxWx3, uint8
    mask: np.ndarray | None    # HxW, uint8 (0 or 255). None for good samples.
    label: int                 # 0 = good, 1 = defect
    name: str


class MVTecADDataset:
    """Loader for MVTec AD folder structure.

    Expected layout:
        root/<category>/train/good/*.png
        root/<category>/test/<defect_type>/*.png
        root/<category>/ground_truth/<defect_type>/*_mask.png
    """

    def __init__(self, root: str | Path, category: str, split: str = "test"):
        self.root = Path(root) / category
        self.category = category
        self.split = split
        if not self.root.exists():
            raise FileNotFoundError(
                f"MVTec AD category not found: {self.root}. "
                f"Use --synthetic to skip dataset download."
            )

    def iter_samples(self) -> Iterator[Sample]:
        if self.split == "train":
            yield from self._iter_train_good()
        else:
            yield from self._iter_test()

    def _iter_train_good(self) -> Iterator[Sample]:
        good_dir = self.root / "train" / "good"
        for p in sorted(good_dir.glob("*.png")):
            img = cv2.imread(str(p), cv2.IMREAD_GRAYSCALE)
            yield Sample(image=img, mask=None, label=0, name=p.stem)

    def _iter_test(self) -> Iterator[Sample]:
        test_dir = self.root / "test"
        gt_dir = self.root / "ground_truth"
        for defect_dir in sorted(test_dir.iterdir()):
            if not defect_dir.is_dir():
                continue
            is_good = defect_dir.name == "good"
            for p in sorted(defect_dir.glob("*.png")):
                img = cv2.imread(str(p), cv2.IMREAD_GRAYSCALE)
                if is_good:
                    mask = None
                    label = 0
                else:
                    mask_path = gt_dir / defect_dir.name / f"{p.stem}_mask.png"
                    mask = (
                        cv2.imread(str(mask_path), cv2.IMREAD_GRAYSCALE)
                        if mask_path.exists()
                        else None
                    )
                    label = 1
                yield Sample(image=img, mask=mask, label=label, name=f"{defect_dir.name}/{p.stem}")


class SyntheticDefectGenerator:
    """Generate synthetic textured surface + injected defects.

    Useful for quick pipeline verification without downloading MVTec AD.
    Produces images that loosely resemble metal/separator surfaces.
    """

    def __init__(self, size: int = 256, seed: int = 0):
        self.size = size
        self.rng = np.random.default_rng(seed)

    def _base_texture(self) -> np.ndarray:
        s = self.size
        noise = self.rng.normal(128, 20, (s, s)).astype(np.float32)
        noise = cv2.GaussianBlur(noise, (5, 5), 1.5)
        gx, gy = np.meshgrid(np.linspace(0, 1, s), np.linspace(0, 1, s))
        shading = 30 * np.sin(2 * np.pi * gx) + 15 * gy
        out = np.clip(noise + shading, 0, 255).astype(np.uint8)
        return out

    def _inject_defect(self, img: np.ndarray) -> tuple[np.ndarray, np.ndarray]:
        mask = np.zeros_like(img)
        defect_type = self.rng.choice(["scratch", "spot", "dent"])
        s = self.size
        if defect_type == "scratch":
            x0, y0 = self.rng.integers(20, s - 20, size=2)
            x1 = x0 + self.rng.integers(-40, 40)
            y1 = y0 + self.rng.integers(-40, 40)
            cv2.line(img, (x0, y0), (x1, y1), 40, thickness=2)
            cv2.line(mask, (x0, y0), (x1, y1), 255, thickness=3)
        elif defect_type == "spot":
            cx, cy = self.rng.integers(30, s - 30, size=2)
            r = int(self.rng.integers(3, 8))
            cv2.circle(img, (cx, cy), r, 200, -1)
            cv2.circle(mask, (cx, cy), r + 1, 255, -1)
        else:  # dent
            cx, cy = self.rng.integers(40, s - 40, size=2)
            axes = (int(self.rng.integers(6, 15)), int(self.rng.integers(3, 7)))
            angle = int(self.rng.integers(0, 180))
            cv2.ellipse(img, (cx, cy), axes, angle, 0, 360, 60, -1)
            cv2.ellipse(mask, (cx, cy), axes, angle, 0, 360, 255, -1)
        return img, mask

    def generate(self, n_good: int = 40, n_bad: int = 20) -> list[Sample]:
        samples = []
        for i in range(n_good):
            samples.append(Sample(self._base_texture(), None, 0, f"good_{i:03d}"))
        for i in range(n_bad):
            img, mask = self._inject_defect(self._base_texture())
            samples.append(Sample(img, mask, 1, f"defect_{i:03d}"))
        return samples


def linescan_simulate(image: np.ndarray, line_height: int = 1) -> np.ndarray:
    """Simulate line-scan camera acquisition.

    A line-scan camera captures one row at a time and accumulates a frame.
    This function adds row-wise illumination drift to mimic real line-scan
    acquisition artifacts that the algorithm must handle.
    """
    out = image.astype(np.float32).copy()
    rng = np.random.default_rng(42)
    drift = rng.normal(0, 2.0, size=(image.shape[0], 1))
    drift_smooth = cv2.GaussianBlur(drift, (1, 9), 0)
    out += drift_smooth
    return np.clip(out, 0, 255).astype(np.uint8)


if __name__ == "__main__":
    import argparse

    parser = argparse.ArgumentParser()
    parser.add_argument("--synthetic", action="store_true")
    parser.add_argument("--num", type=int, default=10)
    parser.add_argument("--out", type=str, default="data/synthetic")
    args = parser.parse_args()

    if args.synthetic:
        out_dir = Path(args.out)
        out_dir.mkdir(parents=True, exist_ok=True)
        gen = SyntheticDefectGenerator()
        samples = gen.generate(n_good=args.num // 2, n_bad=args.num // 2)
        for s in samples:
            cv2.imwrite(str(out_dir / f"{s.name}.png"), s.image)
            if s.mask is not None:
                cv2.imwrite(str(out_dir / f"{s.name}_mask.png"), s.mask)
        print(f"Generated {len(samples)} synthetic samples in {out_dir}")

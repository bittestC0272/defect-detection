#pragma once

#include <opencv2/core.hpp>
#include <vector>

namespace defectvis {

struct DefectBlob {
    cv::Rect bbox;
    double area;
    double aspect_ratio;
    cv::Point2f center;
};

// Classical industrial defect detector.
//
// Pipeline: Gaussian blur -> CLAHE -> adaptive threshold -> morphology open
//           -> connected components -> area/aspect filter.
//
// Designed to run < 5 ms/frame on a 512x512 image (CPU, single thread).
class ClassicalDetector {
public:
    struct Config {
        double gaussian_sigma     = 1.5;
        double clahe_clip_limit   = 2.0;
        int    clahe_tile         = 8;
        int    adaptive_block     = 25;   // forced odd internally
        double adaptive_C         = -3.0;
        int    morph_kernel       = 3;
        double min_area           = 5.0;
        double max_area           = 1.0e5;
    };

    explicit ClassicalDetector(const Config& cfg = {});

    // Run detection. `out_mask` is filled with 8U binary mask (0 / 255).
    std::vector<DefectBlob> detect(const cv::Mat& gray, cv::Mat& out_mask) const;

    // Continuous score map (8U, 0..255) for AUROC-style evaluation.
    cv::Mat score_map(const cv::Mat& gray) const;

    const Config& config() const { return cfg_; }

private:
    Config cfg_;
};

}  // namespace defectvis

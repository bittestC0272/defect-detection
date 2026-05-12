#pragma once

#include <opencv2/core.hpp>

namespace defectvis {

struct DimensionResult {
    double  width_pixels = 0.0;  // sub-pixel measurement
    double  width_mm     = 0.0;  // pixels * mm_per_pixel
    cv::Vec4f edge_left  = {};   // (x1,y1,x2,y2) drawable segment
    cv::Vec4f edge_right = {};
    bool    valid        = false;
};

// Sub-pixel horizontal width measurement.
//
// Calibration: provide mm/pixel from a prior checkerboard procedure.
// Targets ~5 micron repeatability on a 25 mm FOV with 5 MP camera.
class DimensionMeasure {
public:
    explicit DimensionMeasure(double mm_per_pixel = 1.0);

    DimensionResult measure_width(const cv::Mat& gray) const;

    double scale() const { return mm_per_pixel_; }

private:
    double mm_per_pixel_;

    static double subpixel_offset(float a, float b, float c);
};

}  // namespace defectvis

#include "dimension_measure.hpp"

#include <opencv2/imgproc.hpp>
#include <cmath>

namespace defectvis {

DimensionMeasure::DimensionMeasure(double mm_per_pixel)
    : mm_per_pixel_(mm_per_pixel) {}

double DimensionMeasure::subpixel_offset(float a, float b, float c) {
    // Parabolic fit on three neighboring magnitude samples [a, b, c].
    // Returns offset in [-1, +1] from the peak at b.
    float denom = a - 2.0f * b + c;
    if (std::abs(denom) < 1e-6f) return 0.0;
    return 0.5 * static_cast<double>(a - c) / static_cast<double>(denom);
}

DimensionResult DimensionMeasure::measure_width(const cv::Mat& gray) const {
    CV_Assert(gray.type() == CV_8U);

    DimensionResult result;
    if (gray.rows < 8 || gray.cols < 8) return result;

    cv::Mat blurred;
    cv::GaussianBlur(gray, blurred, cv::Size(0, 0), 1.0);

    cv::Mat sobx;
    cv::Sobel(blurred, sobx, CV_32F, 1, 0);

    const int mid = gray.rows / 2;
    cv::Mat sobx_row = sobx.row(mid);  // 1 x cols, CV_32F

    // Take absolute gradient magnitude on this row.
    cv::Mat mag_row(sobx_row.size(), CV_32F);
    for (int x = 0; x < sobx_row.cols; ++x) {
        mag_row.at<float>(0, x) = std::abs(sobx_row.at<float>(0, x));
    }

    // Find two strongest peaks on this scan line — the object edges.
    int left = -1, right = -1;
    float left_v = 0.0f, right_v = 0.0f;
    const int margin = 2;
    const float threshold = 20.0f;  // gradient threshold

    // Left peak: scan from left, take first prominent.
    for (int x = margin; x < sobx_row.cols / 2; ++x) {
        float v = mag_row.at<float>(0, x);
        if (v > threshold && v > left_v) { left_v = v; left = x; }
    }
    // Right peak: scan from right.
    for (int x = sobx_row.cols - margin - 1; x > sobx_row.cols / 2; --x) {
        float v = mag_row.at<float>(0, x);
        if (v > threshold && v > right_v) { right_v = v; right = x; }
    }

    if (left < margin || right >= sobx_row.cols - margin || right <= left) {
        return result;
    }

    // Sub-pixel refinement via parabolic interpolation around each peak.
    double sub_left = static_cast<double>(left) + subpixel_offset(
        mag_row.at<float>(0, left - 1),
        mag_row.at<float>(0, left),
        mag_row.at<float>(0, left + 1));

    double sub_right = static_cast<double>(right) + subpixel_offset(
        mag_row.at<float>(0, right - 1),
        mag_row.at<float>(0, right),
        mag_row.at<float>(0, right + 1));

    result.width_pixels = sub_right - sub_left;
    result.width_mm     = result.width_pixels * mm_per_pixel_;
    result.edge_left    = cv::Vec4f(static_cast<float>(sub_left), static_cast<float>(mid - 5),
                                    static_cast<float>(sub_left), static_cast<float>(mid + 5));
    result.edge_right   = cv::Vec4f(static_cast<float>(sub_right), static_cast<float>(mid - 5),
                                    static_cast<float>(sub_right), static_cast<float>(mid + 5));
    result.valid        = true;
    return result;
}

}  // namespace defectvis

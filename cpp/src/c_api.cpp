// C ABI surface for cross-language interop (C# P/Invoke, etc.).
//
// All pointers are caller-owned; no allocation crosses the boundary.

#include "classical_detector.hpp"
#include "dimension_measure.hpp"

#include <opencv2/core.hpp>

#if defined(_WIN32)
  #define DEFECTVIS_API extern "C" __declspec(dllexport)
#else
  #define DEFECTVIS_API extern "C" __attribute__((visibility("default")))
#endif

namespace dv = defectvis;

// Returns number of defect blobs detected. Fills out_mask (same width/height,
// caller-allocated, 8-bit single channel) with 0 / 255 mask values.
DEFECTVIS_API int defectvis_detect(
    const unsigned char* gray_data, int width, int height, int stride,
    unsigned char* out_mask, int out_stride)
{
    if (!gray_data || !out_mask || width <= 0 || height <= 0) return -1;

    cv::Mat input(height, width, CV_8U,
                  const_cast<unsigned char*>(gray_data),
                  static_cast<size_t>(stride));
    cv::Mat mask;
    dv::ClassicalDetector det;
    auto blobs = det.detect(input, mask);

    cv::Mat out_view(height, width, CV_8U, out_mask, static_cast<size_t>(out_stride));
    mask.copyTo(out_view);
    return static_cast<int>(blobs.size());
}

// Returns measured width in millimeters using sub-pixel edge fitting.
// Returns -1.0 on failure.
DEFECTVIS_API double defectvis_measure_width(
    const unsigned char* gray_data, int width, int height, int stride,
    double mm_per_pixel)
{
    if (!gray_data || width <= 0 || height <= 0) return -1.0;

    cv::Mat input(height, width, CV_8U,
                  const_cast<unsigned char*>(gray_data),
                  static_cast<size_t>(stride));
    dv::DimensionMeasure m(mm_per_pixel);
    auto r = m.measure_width(input);
    return r.valid ? r.width_mm : -1.0;
}

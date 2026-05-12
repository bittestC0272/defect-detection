#include "classical_detector.hpp"

#include <opencv2/imgproc.hpp>

namespace defectvis {

ClassicalDetector::ClassicalDetector(const Config& cfg) : cfg_(cfg) {}

std::vector<DefectBlob> ClassicalDetector::detect(const cv::Mat& gray, cv::Mat& out_mask) const {
    CV_Assert(gray.type() == CV_8U);

    cv::Mat blurred;
    cv::GaussianBlur(gray, blurred, cv::Size(0, 0), cfg_.gaussian_sigma);

    cv::Mat normalized;
    auto clahe = cv::createCLAHE(cfg_.clahe_clip_limit,
                                 cv::Size(cfg_.clahe_tile, cfg_.clahe_tile));
    clahe->apply(blurred, normalized);

    int block = cfg_.adaptive_block | 1;  // must be odd
    cv::Mat binary;
    cv::adaptiveThreshold(normalized, binary, 255,
                          cv::ADAPTIVE_THRESH_MEAN_C,
                          cv::THRESH_BINARY_INV,
                          block, cfg_.adaptive_C);

    cv::Mat kernel = cv::getStructuringElement(
        cv::MORPH_RECT, cv::Size(cfg_.morph_kernel, cfg_.morph_kernel));
    cv::Mat opened;
    cv::morphologyEx(binary, opened, cv::MORPH_OPEN, kernel);

    cv::Mat labels, stats, centroids;
    int n = cv::connectedComponentsWithStats(opened, labels, stats, centroids, 8, CV_32S);

    std::vector<DefectBlob> blobs;
    out_mask = cv::Mat::zeros(gray.size(), CV_8U);
    blobs.reserve(static_cast<size_t>(n));

    for (int i = 1; i < n; ++i) {  // 0 = background
        double area = stats.at<int>(i, cv::CC_STAT_AREA);
        if (area < cfg_.min_area || area > cfg_.max_area) continue;

        cv::Rect rect(stats.at<int>(i, cv::CC_STAT_LEFT),
                      stats.at<int>(i, cv::CC_STAT_TOP),
                      stats.at<int>(i, cv::CC_STAT_WIDTH),
                      stats.at<int>(i, cv::CC_STAT_HEIGHT));
        double aspect = rect.height > 0
            ? static_cast<double>(rect.width) / rect.height
            : 0.0;
        cv::Point2f c(static_cast<float>(centroids.at<double>(i, 0)),
                      static_cast<float>(centroids.at<double>(i, 1)));

        blobs.push_back(DefectBlob{rect, area, aspect, c});
        out_mask.setTo(255, labels == i);
    }
    return blobs;
}

cv::Mat ClassicalDetector::score_map(const cv::Mat& gray) const {
    CV_Assert(gray.type() == CV_8U);

    cv::Mat blurred;
    cv::GaussianBlur(gray, blurred, cv::Size(0, 0), cfg_.gaussian_sigma);

    cv::Mat normalized;
    auto clahe = cv::createCLAHE(cfg_.clahe_clip_limit,
                                 cv::Size(cfg_.clahe_tile, cfg_.clahe_tile));
    clahe->apply(blurred, normalized);

    cv::Mat gx, gy;
    cv::Sobel(normalized, gx, CV_32F, 1, 0);
    cv::Sobel(normalized, gy, CV_32F, 0, 1);
    cv::Mat mag;
    cv::magnitude(gx, gy, mag);

    cv::Mat score_u8;
    cv::normalize(mag, score_u8, 0, 255, cv::NORM_MINMAX, CV_8U);
    return score_u8;
}

}  // namespace defectvis

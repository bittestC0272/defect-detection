// defect_cli — standalone CLI for the C++ defect-detection core.
//
// Subcommands:
//   detect    <input> <output>            -- overlay detected defect bboxes
//   measure   <input> <mm_per_pixel>      -- sub-pixel horizontal width
//   benchmark <input> <iterations>        -- mean ms/frame on the classical pipeline

#include "classical_detector.hpp"
#include "dimension_measure.hpp"

#include <opencv2/imgcodecs.hpp>
#include <opencv2/imgproc.hpp>

#include <chrono>
#include <cstdlib>
#include <iostream>
#include <string>

using namespace defectvis;

static void usage() {
    std::cout
        << "usage:\n"
        << "  defect_cli detect    <input.png> <output.png>\n"
        << "  defect_cli measure   <input.png> <mm_per_pixel>\n"
        << "  defect_cli benchmark <input.png> <iterations>\n";
}

static int run_detect(const std::string& in, const std::string& out) {
    cv::Mat img = cv::imread(in, cv::IMREAD_GRAYSCALE);
    if (img.empty()) {
        std::cerr << "failed to load: " << in << "\n";
        return 1;
    }
    ClassicalDetector det;
    cv::Mat mask;
    auto blobs = det.detect(img, mask);

    cv::Mat overlay;
    cv::cvtColor(img, overlay, cv::COLOR_GRAY2BGR);
    for (const auto& b : blobs) {
        cv::rectangle(overlay, b.bbox, cv::Scalar(0, 0, 255), 2);
    }
    cv::imwrite(out, overlay);
    std::cout << "detected " << blobs.size() << " defect blob(s) -> " << out << "\n";
    return 0;
}

static int run_measure(const std::string& in, double mm_per_px) {
    cv::Mat img = cv::imread(in, cv::IMREAD_GRAYSCALE);
    if (img.empty()) {
        std::cerr << "failed to load: " << in << "\n";
        return 1;
    }
    DimensionMeasure m(mm_per_px);
    auto r = m.measure_width(img);
    if (!r.valid) {
        std::cerr << "no edges found\n";
        return 1;
    }
    std::cout << "width = " << r.width_pixels << " px"
              << " = "      << r.width_mm     << " mm\n";
    return 0;
}

static int run_benchmark(const std::string& in, int iters) {
    cv::Mat img = cv::imread(in, cv::IMREAD_GRAYSCALE);
    if (img.empty()) {
        std::cerr << "failed to load: " << in << "\n";
        return 1;
    }
    ClassicalDetector det;
    cv::Mat mask;

    for (int i = 0; i < 5; ++i) det.detect(img, mask);  // warmup

    auto t0 = std::chrono::high_resolution_clock::now();
    for (int i = 0; i < iters; ++i) det.detect(img, mask);
    auto t1 = std::chrono::high_resolution_clock::now();

    double ms = std::chrono::duration<double, std::milli>(t1 - t0).count() / iters;
    std::cout << "avg time: " << ms << " ms/frame  (" << iters << " iters, "
              << img.cols << "x" << img.rows << ")\n";
    return 0;
}

int main(int argc, char** argv) {
    if (argc < 2) { usage(); return 1; }
    std::string mode = argv[1];
    if (mode == "detect"    && argc == 4) return run_detect(argv[2], argv[3]);
    if (mode == "measure"   && argc == 4) return run_measure(argv[2], std::atof(argv[3]));
    if (mode == "benchmark" && argc == 4) return run_benchmark(argv[2], std::atoi(argv[3]));
    usage();
    return 1;
}

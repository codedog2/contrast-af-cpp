// main.cpp
// Contrast-Detection Auto-Focus — CLI driver.
//
// Scans a folder for images (typically a focus bracket), computes three
// classical sharpness metrics for each, and reports the in-focus frame.
//
// Usage:
//   af_select <image_folder> [--csv out.csv] [--regions]

#include "image.hpp"
#include "sharpness.hpp"

#include <algorithm>
#include <chrono>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <string>
#include <vector>

namespace fs = std::filesystem;

namespace {

struct Scores {
    double vol = 0.0;     // Variance of Laplacian
    double ten = 0.0;     // Tenengrad
    double mlap = 0.0;    // Modified Laplacian
};

bool is_image_file(const fs::path& p) {
    std::string ext = p.extension().string();
    std::transform(ext.begin(), ext.end(), ext.begin(),
                   [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
    return ext == ".jpg" || ext == ".jpeg" || ext == ".png"
        || ext == ".bmp" || ext == ".tga" || ext == ".gif";
}

std::string truncate_name(const std::string& s, size_t n) {
    if (s.size() <= n) return s;
    return s.substr(0, n - 1) + ".";
}

void print_usage(const char* prog) {
    std::cerr << "Usage: " << prog << " <image_folder> [--csv out.csv] [--regions]\n"
              << "\n"
              << "  <image_folder>   Folder containing a focus bracket (JPEG/PNG/BMP/TGA/GIF).\n"
              << "  --csv FILE       Export per-image scores as CSV.\n"
              << "  --regions        Print a 3x3 region-wise sharpness map for the best frame.\n";
}

}  // namespace

int main(int argc, char** argv) {
    if (argc < 2) {
        print_usage(argv[0]);
        return 1;
    }

    // Recognise -h / --help when given as the first argument.
    {
        std::string a1 = argv[1];
        if (a1 == "-h" || a1 == "--help") {
            print_usage(argv[0]);
            return 0;
        }
    }

    std::string folder = argv[1];
    std::string csv_path;
    bool show_regions = false;

    for (int i = 2; i < argc; ++i) {
        std::string arg = argv[i];
        if (arg == "--csv" && i + 1 < argc) {
            csv_path = argv[++i];
        } else if (arg == "--regions") {
            show_regions = true;
        } else if (arg == "-h" || arg == "--help") {
            print_usage(argv[0]);
            return 0;
        } else {
            std::cerr << "Unknown argument: " << arg << "\n";
            print_usage(argv[0]);
            return 1;
        }
    }

    if (!fs::exists(folder) || !fs::is_directory(folder)) {
        std::cerr << "Folder not found: " << folder << "\n";
        return 1;
    }

    std::vector<std::string> image_paths;
    for (const auto& entry : fs::directory_iterator(folder)) {
        if (entry.is_regular_file() && is_image_file(entry.path())) {
            image_paths.push_back(entry.path().string());
        }
    }
    std::sort(image_paths.begin(), image_paths.end());

    if (image_paths.empty()) {
        std::cerr << "No image files found in " << folder << "\n";
        return 1;
    }

    std::cout << "[AF] Analyzing " << image_paths.size() << " image(s) in "
              << folder << "\n\n";

    std::vector<Scores> all_scores(image_paths.size());
    std::vector<std::vector<double>> all_regions(image_paths.size());
    std::vector<int> dims_w(image_paths.size(), 0);
    std::vector<int> dims_h(image_paths.size(), 0);

    for (size_t i = 0; i < image_paths.size(); ++i) {
        auto t0 = std::chrono::steady_clock::now();
        af::Image img = af::load_image(image_paths[i]);
        if (img.empty()) {
            std::cerr << "  ! Failed to decode " << image_paths[i] << "\n";
            continue;
        }
        auto gray = af::rgb_to_grayscale(img.data.data(), img.width, img.height, img.channels);
        Scores s;
        s.vol  = af::variance_of_laplacian(gray, img.width, img.height);
        s.ten  = af::tenengrad(gray, img.width, img.height);
        s.mlap = af::modified_laplacian(gray, img.width, img.height);
        all_scores[i] = s;
        dims_w[i] = img.width;
        dims_h[i] = img.height;

        if (show_regions) {
            all_regions[i] = af::region_sharpness_map_3x3(gray, img.width, img.height);
        }

        auto t1 = std::chrono::steady_clock::now();
        double ms = std::chrono::duration<double, std::milli>(t1 - t0).count();
        std::cout << "  [" << std::setw(2) << (i + 1) << "/" << image_paths.size() << "] "
                  << std::left << std::setw(28)
                  << truncate_name(fs::path(image_paths[i]).filename().string(), 28)
                  << std::right
                  << " " << img.width << "x" << img.height
                  << "  " << std::fixed << std::setprecision(1) << ms << " ms\n";
    }
    std::cout << "\n";

    int best_vol = 0, best_ten = 0, best_mlap = 0;
    for (size_t i = 1; i < all_scores.size(); ++i) {
        if (all_scores[i].vol  > all_scores[best_vol].vol)  best_vol  = static_cast<int>(i);
        if (all_scores[i].ten  > all_scores[best_ten].ten)  best_ten  = static_cast<int>(i);
        if (all_scores[i].mlap > all_scores[best_mlap].mlap) best_mlap = static_cast<int>(i);
    }

    std::cout << "+-----+----------------------------+--------------+--------------+--------------+\n";
    std::cout << "|  #  | Filename                   |  VarLapl.    |  Tenengrad   |  ModLapl.    |\n";
    std::cout << "+-----+----------------------------+--------------+--------------+--------------+\n";
    for (size_t i = 0; i < image_paths.size(); ++i) {
        std::string fn = truncate_name(fs::path(image_paths[i]).filename().string(), 26);
        char marker_v = (static_cast<int>(i) == best_vol)  ? '*' : ' ';
        char marker_t = (static_cast<int>(i) == best_ten)  ? '*' : ' ';
        char marker_m = (static_cast<int>(i) == best_mlap) ? '*' : ' ';
        std::cout << "| " << std::setw(3) << i << " | " << std::left << std::setw(26) << fn << std::right
                  << " | " << std::setw(11) << std::fixed << std::setprecision(2) << all_scores[i].vol  << marker_v
                  << " | " << std::setw(11) << all_scores[i].ten  << marker_t
                  << " | " << std::setw(11) << all_scores[i].mlap << marker_m
                  << " |\n";
    }
    std::cout << "+-----+----------------------------+--------------+--------------+--------------+\n";
    std::cout << "  (* = highest score for that metric)\n\n";

    std::cout << "In-focus frame:\n";
    std::cout << "  Variance of Laplacian -> " << fs::path(image_paths[best_vol]).filename().string()  << "\n";
    std::cout << "  Tenengrad             -> " << fs::path(image_paths[best_ten]).filename().string()  << "\n";
    std::cout << "  Modified Laplacian    -> " << fs::path(image_paths[best_mlap]).filename().string() << "\n";

    bool consensus = (best_vol == best_ten) && (best_ten == best_mlap);
    if (consensus) {
        std::cout << "  Consensus across all metrics: index " << best_vol << "\n";
    } else {
        std::cout << "  No consensus; metrics disagree (this is normal under low light or low texture).\n";
    }

    if (!csv_path.empty()) {
        std::ofstream csv(csv_path);
        if (!csv) {
            std::cerr << "Failed to open " << csv_path << " for writing\n";
        } else {
            csv << "index,filename,width,height,variance_of_laplacian,tenengrad,modified_laplacian\n";
            for (size_t i = 0; i < image_paths.size(); ++i) {
                csv << i << ","
                    << fs::path(image_paths[i]).filename().string() << ","
                    << dims_w[i] << "," << dims_h[i] << ","
                    << all_scores[i].vol  << ","
                    << all_scores[i].ten  << ","
                    << all_scores[i].mlap << "\n";
            }
            std::cout << "\n[AF] CSV written to " << csv_path << "\n";
        }
    }

    if (show_regions) {
        std::cout << "\n=== 3x3 Region-Wise Sharpness Map (Variance of Laplacian) ===\n";
        std::cout << "Best frame: " << fs::path(image_paths[best_vol]).filename().string() << "\n\n";
        const auto& r = all_regions[best_vol];
        if (r.size() == 9) {
            // Find peak region for arrow indicator
            int peak = 0;
            for (int k = 1; k < 9; ++k) if (r[k] > r[peak]) peak = k;

            for (int ry = 0; ry < 3; ++ry) {
                std::cout << "  ";
                for (int rx = 0; rx < 3; ++rx) {
                    int idx = ry * 3 + rx;
                    char m = (idx == peak) ? '*' : ' ';
                    std::cout << std::fixed << std::setprecision(1)
                              << std::setw(10) << r[idx] << m;
                }
                std::cout << "\n";
            }
            const char* names[] = {"top-left", "top-center", "top-right",
                                   "middle-left", "center", "middle-right",
                                   "bottom-left", "bottom-center", "bottom-right"};
            std::cout << "\n  Peak region (active AF point): " << names[peak] << "\n";
        }
    }

    return 0;
}

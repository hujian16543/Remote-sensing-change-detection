#pragma once

#include <vector>
#include <string>
#include <cstdint>

// 跨平台符号导出宏（与 tiff_io.hpp 一致）：
//   覆盖 nanobind 全局设置的 -fvisibility=hidden
#if defined(_WIN32)
  #define SPATIAL_API __declspec(dllexport)
#else
  #define SPATIAL_API __attribute__((visibility("default")))
#endif

//像素坐标
struct PixelCoord {
    int row;
    int col;

    bool operator==(const PixelCoord& other) const {
        return row == other.row && col == other.col;
    }
    bool operator!=(const PixelCoord& other) const {
        return !(*this == other);
    }
};

//一个变化区域
struct Region {
    int label;
    int pixel_count;
    double are_m2;
    std::vector<PixelCoord> pixels;
};

//连通域提取: mask -> 各个变化区域
SPATIAL_API std::vector<Region> extract_regions(const uint8_t* mask, int width, int height,
const double geo_transform[6]);

//Douglas_Peucker 边界简化
// static std::vector<PixelCoord> simplify_boundary(const std::vector<PixelCoord>& ring, double tolerance);

//区域列表 -> GeoJSON 字符串
SPATIAL_API std::string regions_to_geojson(const std::vector<Region>& regions, const double geo_transform[6]);

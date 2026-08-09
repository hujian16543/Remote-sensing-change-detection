#pragma once

#include <vector>
#include <string>
#include <cstdint>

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
std::vector<Region> extract_regions(const uint8_t* mask, int width, int height,
const double geo_transform[6]);

//Douglas_Peucker 边界简化
// static std::vector<PixelCoord> simplify_boundary(const std::vector<PixelCoord>& ring, double tolerance);

//区域列表 -> GeoJSON 字符串
std::string regions_to_geojson(const std::vector<Region>& regions, const double geo_transform[6]);

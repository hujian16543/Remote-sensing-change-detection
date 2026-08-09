#pragma once

#include <string>
#include <vector>
#include <cstdint>

struct RasterData {
    int width = 0;
    int height = 0;
    int band_count = 0;
    std::vector<uint16_t> pixels;  // 所有波段交织: band0[0..N], band1[0..N], ...
    double geo_transform[6] = {};  // GDAL 仿射变换 6 参数
    std::string projection;        // WKT / PROJ 字符串
};

// 读取 GeoTIFF 全部波段，返回像素数组 + 元数据
auto read_raster(const std::string& filepath) -> RasterData;

// 打印版本号（保留，调试用）
void print_gdal_version();
void write_raster(const std::string& path, const uint8_t* data,int width, int height, int band_count, const double geo_transform[6], const std::string& projection);
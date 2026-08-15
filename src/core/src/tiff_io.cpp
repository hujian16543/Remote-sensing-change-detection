#include "spatial/tiff_io.hpp"
#include <gdal_priv.h>
#include <iostream>

// ---------------------------------------------------------------------------
// print_gdal_version
// ---------------------------------------------------------------------------
void print_gdal_version()
{
    std::cout << "GDAL Version: " << GDALVersionInfo("--version") << std::endl;
}


// ---------------------------------------------------------------------------
// read_raster
// ---------------------------------------------------------------------------
// 1. GDALAllRegister    — 注册所有驱动（GTiff/PNG/...），只调一次
// 2. GDALOpen           — 打开文件，返回 GDALDataset 句柄
// 3. GetRasterXSize/YSize/Count — 读元数据
// 4. RasterData::pixels.resize  — 预分配 vector，band-sequential 布局
//    内存 = [B0 全部像素][B1 全部像素]...[Bn 全部像素]
// 5. for b in 1..bands  — 逐波段 RasterIO(GF_Read)，写入 vector 对应偏移
// 6. GetGeoTransform + GetProjectionRef — 读空间参考
// 7. GDALClose           — 释放句柄
auto read_raster(const std::string& filepath) -> RasterData{
    // ① 注册 GDAL 驱动
    GDALAllRegister();

    // ② 以只读模式打开 GeoTIFF
    auto* dataset = (GDALDataset*)GDALOpen(filepath.c_str(), GA_ReadOnly);
    if (!dataset) {
        std::cerr << "打开失败: " << filepath << std::endl;
        return {};
    }

    RasterData result;

    // ③ 读取元数据
    result.width      = dataset->GetRasterXSize();   // 列数
    result.height     = dataset->GetRasterYSize();   // 行数
    result.band_count = dataset->GetRasterCount();   // 波段数

    // ④ 预分配像素缓冲区 (band-sequential)
    int pixels_per_band = result.width * result.height;
    result.pixels.resize(pixels_per_band * result.band_count);

    // ⑤ 逐波段读取
    for (int b = 1; b <= result.band_count; ++b) {
        GDALRasterBand* band = dataset->GetRasterBand(b);

        // 目标偏移: 波段 1 → vector[0..65535], 波段 2 → vector[65536..131071]
        uint16_t* dest = result.pixels.data() + (b - 1) * pixels_per_band;

        // GF_Read: 从 TIFF 读入 dest 指向的缓冲区
        CPLErr err = band->RasterIO(
            GF_Read,             // 方向: 读
            0, 0,                // 从影像 (0,0) 开始
            result.width, result.height,
            dest,                // 目标缓冲区
            result.width, result.height,
            GDT_UInt16,          // 每个像素 uint16_t (2 字节)
            0, 0                 // 行间/像素间额外字节偏移 = 0
        );
        if (err != CE_None) {
            std::cerr << "GDAL 读文件失败: " << filepath << std::endl;
            return {};
        }
    }

    // ⑥ 读取空间参考
    dataset->GetGeoTransform(result.geo_transform);
    result.projection = dataset->GetProjectionRef();

    // ⑦ 关闭
    GDALClose(dataset);

    return result;
}


// ---------------------------------------------------------------------------
// write_raster
// ---------------------------------------------------------------------------
// 1. GDALAllRegister       — 注册驱动
// 2. GetDriverByName       — 拿 GTiff 格式驱动（写必须指定格式）
// 3. driver->Create        — 创建空白 GeoTIFF 文件
// 4. SetGeoTransform + SetProjection — 写空间参考
// 5. for b in 1..bands     — 逐波段 RasterIO(GF_Write)
// 6. GDALClose             — 关文件，数据落盘
void write_raster(const std::string& path,
                  const uint8_t* data,
                  int width,
                  int height,
                  int band_count,
                  const double geo_transform[6],
                  const std::string& projection)
{
    // ① 注册
    GDALAllRegister();

    // ② 获取 GTiff 驱动
    GDALDriver* driver = GetGDALDriverManager()->GetDriverByName("GTiff");
    if (!driver) {
        std::cerr << "GTiff 驱动不可用" << std::endl;
        return;
    }

    // ③ 创建新文件 (GDT_Byte = uint8_t)
    GDALDataset* dataset = driver->Create(
        path.c_str(),
        width, height, band_count,
        GDT_Byte,     // 像素类型: 1 字节无符号整数 (0-255)
        nullptr       // 创建选项: nullptr = 默认 (不做压缩、不分块)
    );
    if (!dataset) {
        std::cerr << "创建失败: " << path << std::endl;
        return;
    }

    // ④ 写入空间参考
    // GDAL SetGeoTransform 要求非 const double*，先把 const 入参拷贝成可变数组
    double gt_copy[6];
    for (int i = 0; i < 6; ++i) gt_copy[i] = geo_transform[i];
    dataset->SetGeoTransform(gt_copy);
    dataset->SetProjection(projection.c_str());

    // ⑤ 逐波段写入像素
    int pixels_per_band = width * height;
    for (int b = 1; b <= band_count; ++b) {
        GDALRasterBand* band = dataset->GetRasterBand(b);

        // 数据源: buffer + 波段偏移
        const uint8_t* src = data + (b - 1) * pixels_per_band;

        // GF_Write: 从 src 缓冲区写入 TIFF
        CPLErr err = band->RasterIO(
            GF_Write,            // 方向: 写
            0, 0,
            width, height,
            const_cast<uint8_t*>(src),   // GDAL C API 的 pData 是 void*
            width, height,
            GDT_Byte,            // 每个像素 uint8_t (1 字节)
            0, 0
        );
        if (err != CE_None) {
            std::cerr << "GDAL 写文件失败: " << path << std::endl;
            return;
        }
    }

    // ⑥ 关闭 (数据落盘)
    GDALClose(dataset);
}

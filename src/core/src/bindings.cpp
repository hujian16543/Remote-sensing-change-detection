#include <nanobind/nanobind.h>
#include <nanobind/stl/string.h>
#include <nanobind/stl/vector.h>
#include <stdexcept>
#include <nanobind/ndarray.h>
#include "spatial/tiff_io.hpp"
#include "spatial/stats.hpp"
#include <vector>

namespace nb = nanobind;

// =========================================================================
// nanobind 模块: _spatial
// 
// 编译后生成 _spatial.cp314-win_amd64.pyd，Python 侧 import _spatial 使用。
//
// 数据流向:
//   read_raster:  磁盘 → GDAL(C++) → ndarray(Python)  [零拷贝]
//   write_raster: ndarray(Python) → GDAL(C++) → 磁盘   [零拷贝]
// =========================================================================

NB_MODULE(_spatial, m) {
    //打印版本号
    m.def("print_gdal_version", &print_gdal_version);
    // read_raster(path) → (array, w, h, bands, geo, projection)
    // ---------------------------------------------------------------------
    // Python 调用: _spatial.read_raster("before.tif")
    // 返回: numpy.ndarray (3, 256, 256) uint16, 零拷贝
    m.def("read_raster", [](const std::string& path) {
        // ① 调 C++ 读栅格
        RasterData data = read_raster(path);
        if (data.width == 0) {
            throw std::runtime_error("Error reading raster: " + path);
        }

        // ② pixels vector 所有权转移到堆（std::move 零拷贝）
        //    lambda 返回后 data 销毁，但 numpy 还要用数据 → 必须逃逸到堆
        auto* pixels_ptr = new std::vector<uint16_t>(std::move(data.pixels));

        // ③ capsule = 堆内存的"遗嘱"
        //    Python gc 回收 ndarray 时 → 自动触发 capsule.deleter → delete
        nb::capsule owner(pixels_ptr, [](void* p) noexcept {
            delete static_cast<std::vector<uint16_t>*>(p);
        });

        // ④ shape: (bands, height, width)，与 band-sequential 内存布局对齐
        size_t shape[3] = {
            static_cast<size_t>(data.band_count),
            static_cast<size_t>(data.height),
            static_cast<size_t>(data.width)
        };

        // ⑤ 裸指针 + shape + owner → numpy.ndarray (零拷贝)
        auto array = nb::ndarray<nb::numpy, uint16_t>(
            pixels_ptr->data(),   // 数据指针
            3,                    // 三维
            shape,                // 各维大小
            owner                 // 生命周期绑定
        );

        // ⑥ geo_transform[6] → vector<double>，nanobind 自动转 Python list
        auto gt = data.geo_transform;
        std::vector<double> gt_vec = {
            gt[0], gt[1], gt[2],
            gt[3], gt[4], gt[5]
        };

        // ⑦ 返回 tuple，nanobind 自动转换:
        //    vector<double> → list, string → str, int → int
        return nb::make_tuple(array, data.width, data.height,
                              data.band_count, gt_vec, data.projection);
    });

    // ---------------------------------------------------------------------
    // write_raster(path, mask, geo, projection)

    // Python 调用: _spatial.write_raster("change.tif", mask_array, geo_list, proj)
    // mask:  numpy.ndarray (H, W) bool/uint8 或 (B, H, W) uint8
    // geo:   Python list of 6 floats
    m.def("write_raster", [](const std::string& path,
                              nb::ndarray<nb::numpy, uint8_t> mask,
                              std::vector<double> geo,
                              const std::string& projection) {
        // ① 解析 shape: 兼容 2D (H,W) 和 3D (B,H,W)
        int b = mask.ndim() == 3 ? static_cast<int>(mask.shape(0)) : 1;     
        int h = mask.shape(1);
        int w = mask.shape(2);
        // ② vector<double> → double[6]，geo 由 nanobind 自动从 Python list 转换
        double gt[6];
        for (int i = 0; i < 6; ++i) gt[i] = geo[i];

        // ③ 调 C++ write_raster（mask.data() 指向 numpy 底层内存, 零拷贝读）
        write_raster(path, mask.data(), w, h, b, gt, projection);
    });

    m.def("mask_to_geojson", [](nb::ndarray<nb::numpy, uint8_t> mask,
                                    std::vector<double> geo) {
        int h = (int)mask.shape(0);
        int w = (int)mask.shape(1);
        double gt[6];
        for (int i = 0; i < 6; ++i) gt[i] = geo[i];

        auto regions = extract_regions(mask.data(), w, h, gt);
        return regions_to_geojson(regions, gt);
    });


}

#include "spatial/stats.hpp"
#include <algorithm>
#include <unordered_map>
#include <unordered_set>
#include <numeric>
#include <climits>
#include <cmath>
#include <nlohmann/json.hpp>

// ============================================================================
// 并查集 — 用于 Two-Pass 连通域标记中合并等价标签
// parent[i] = i 的根节点，路径压缩 + 按秩合并（编号小的作根）
// ============================================================================
struct UnionFind {
    std::vector<int> parent;
    UnionFind(int n) : parent(n) {
        std::iota(parent.begin(), parent.end(), 0);  // 初始每个元素自成一派
    }
    // 查找根节点，路径压缩：把沿途节点直接挂到根上，O(α(n)) 接近常数
    int find(int x) {
        if (parent[x] != x) {
            parent[x] = find(parent[x]);
        }
        return parent[x];
    }
    // 合并 x 和 y 所在集合：编号小的作为新根
    void unite(int x, int y) {
        int fx = find(x), fy = find(y);
        if (fx < fy) std::swap(fx, fy);
        parent[fx] = fy;
    }
};

// ============================================================================
// extract_regions — Two-Pass 连通域提取
//
// Pass 1: 逐行扫描，检查左/上邻居，分配临时标签或记录等价关系
// Pass 2: 用 UnionFind 统一标签，按根标签分组建 Region
//
// 输入: mask (0=背景, 非0=前景区), width, height, geo_transform[6]
// 输出: vector<Region>，每个 Region 含所有像素坐标、面积(m²)
// ============================================================================
  std::vector<Region> extract_regions(const uint8_t* mask, int width, int height, const double geo_transform[6]){
    // 临时标签图，0 = 未标记/背景
    std::vector<int> labels(width * height, 0);
    UnionFind uf(width * height);
    int next_label = 1;  // 下一个可用的临时标签编号

    // ====== Pass 1: 逐像素分配临时标签 ======
    for(int r = 0; r < height; ++r){
        for(int c = 0; c < width; ++c){
            if(mask[r * width + c] == 0) continue; // 背景跳过

            // 只看已扫描过的邻居：左、上（右和下还没扫到）
            int left = c > 0 ? labels[r * width + c - 1] : 0;
            int top = r > 0 ? labels[(r - 1) * width + c] : 0;

            if(left == 0 && top == 0){
                // 两个邻居都无标签 → 新连通域，分配新标签
                labels[r * width + c] = next_label++;
            } else if(left != 0 && top == 0){
                // 只有左邻居有标签 → 继承
                labels[r * width + c] = left;
            } else if(left == 0 && top != 0){
                // 只有上邻居有标签 → 继承
                labels[r * width + c] = top;
            } else {
                // 左和上都有标签 → 两者属于同一连通域，记录等价关系
                int root_l = uf.find(left);
                int root_t = uf.find(top);

                if(root_l != root_t) uf.unite(root_l, root_t);  // 合并为同一集合
                labels[r * width + c] = std::min(left, top);    // 取较小标签
            }
        }
    }

    // ====== Pass 2: 统一标签 → 按根分组建 Region ======
    std::unordered_map<int, Region> region_map;
    for(int r = 0; r < height; ++r){
        for(int c = 0; c < width; ++c){
            int lbl = labels[r * width + c];
            if(lbl == 0) continue; // 背景跳过
            int root = uf.find(lbl);                     // 找到该像素所属连通域的根标签
            region_map[root].pixels.push_back({r, c});   // 归入对应 Region
        }
    }

    // 单像素地理面积 = |gt[1]*gt[5] - gt[2]*gt[4]|（2×2 子矩阵行列式）
    double pixel_area = std::abs((geo_transform[1] * geo_transform[5]) - (geo_transform[2] * geo_transform[4]));
    std::vector<Region> regions;
    int label = 1;
    for(auto& [root, region] : region_map){
        region.label = label++;                          // 展示用标签（1,2,3...）
        region.pixel_count = (int)region.pixels.size();
        region.are_m2 = region.pixel_count * pixel_area; // 计算真实面积
        regions.push_back(std::move(region));
    }
    return regions;
  }




  // ============================================================================
  // Moore 邻域追踪 — 从无序像素集中提取有序外轮廓
  //
  // 8 邻域方向，顺时针：右(0)、右下(1)、下(2)、左下(3)、
  //                       左(4)、左上(5)、上(6)、右上(7)
  // ============================================================================
  //8领域方向,顺时针右，右下，下，左下，左，左上，上，右上
  static const int DR[8] = {0, 1, 1, 1, 0, -1, -1, -1};
  static const int DC[8] = {1, 1, 0, -1, -1, -1, 0, 1};

  static std::vector<std::vector<PixelCoord>> extract_boundary(const std::vector<PixelCoord>& pixels){
    if(pixels.size() < 3) return {{}}; // 少于3个像素点无法形成边界
    std::vector<std::vector<PixelCoord>> all_rings;
    // ① 构建 hash set（坐标 → uint64_t），O(1) 查成员
    std::unordered_set<uint64_t> pixel_set;
    for(const auto& p : pixels){
        pixel_set.insert(((uint64_t)p.row << 32) | (uint32_t)p.col);  // row 高32位 | col 低32位
    }
    auto in_region = [&](int r, int c) {
        return pixel_set.count(((uint64_t)r << 32) | (uint32_t)c) > 0;
    };

    // 判断边界像素：8 个邻居中有至少一个不在区域内
    auto is_boundary = [&](int r, int c){
        for(int d = 0; d < 8; ++d){
            if(!in_region(r+DR[d], c+DC[d])) return true;
        }
        return false;
    };

    // ③ 追踪主循环：顺时针扫 8 邻域，找未访问的区域像素
    std::unordered_set<uint64_t> visited;  // 防回头、防死循环
    std::vector<PixelCoord> ring;
    
    auto trace_ring = [&](PixelCoord start) -> std::vector<PixelCoord>{
          std::vector<PixelCoord> ring = {start};
          int cur_r = start.row, cur_c = start.col;
          while(true){ 
            bool found = false;
            for(int d = 0; d < 8; ++d){ 
                int nr = cur_r + DR[d];
                int nc = cur_c + DC[d];
                if(in_region(nr, nc) && is_boundary(nr, nc) && !visited.count(((uint64_t)nr << 32) | (uint32_t)nc)){
                    ring.push_back({nr, nc});
                    if(nr == start.row && nc == start.col) return ring; // 回到起点，闭合环
                    visited.insert(((uint64_t)nr << 32) | (uint32_t)nc);
                    cur_r = nr;
                    cur_c = nc;
                    found = true;
                    break; // 找到下一个边界像素，继续追踪
                }
            }
            if(!found) break; // 未找到下一个边界像素，追踪结束
        }
        return ring;
    };
    for(const auto& p : pixels){
        if(!is_boundary(p.row, p.col)) continue; // 不是边界像素跳过
        if(visited.count(((uint64_t)p.row << 32) | (uint32_t)p.col)) continue; // 已访问过跳过
        auto ring = trace_ring(p);
        if(ring.size() >= 10) all_rings.push_back(std::move(ring));
    }
    return all_rings;
}


// ============================================================================
// 点到线段 AB 的距离 — Douglas-Peucker 的基础度量
// 公式: |dy*(p.col-a.col) - dx*(p.row-a.row)| / sqrt(dx²+dy²)
// ============================================================================
static double point_line_dist(const PixelCoord& p, const PixelCoord& a, const PixelCoord& b){
    double dx = (double)(b.col - a.col);
    double dy = (double)(b.row - a.row);
    double len2 = dx * dx + dy * dy;
    if(len2 < 1e-9){
        // A、B 重合，退化为点到点距离
        double ddx = (double)(p.col - a.col);
        double ddy = (double)(p.row - a.row);
        return std::sqrt(ddx * ddx + ddy * ddy);
    }
    // 叉积面积 / 底边长 = 点到直线的垂直距离
    return std::abs(dy * (double)(p.col - a.col) - dx * (double)(p.row - a.row))/std::sqrt(len2);
}

// ============================================================================
// Douglas-Peucker 递归核心
//
// 连 lo-hi 弦线，找最远点:
//   最远距离 > eps → 该点保留，以此为界拆两段递归
//   最远距离 ≤ eps → 中间所有点删除
// ============================================================================
static void dp_recurse(const std::vector<PixelCoord>& ring, int lo, int hi, double eps, std::vector<bool>& keep){
    if(hi - lo <= 1) return; // 相邻点，中间没东西可删

    // 找离弦线 lo→hi 最远的点
    double max_d = 0;
    int max_i = lo;
    for(int i = lo + 1; i < hi; i++){
        double d = point_line_dist(ring[i], ring[lo], ring[hi]);
        if(d > max_d){
            max_d = d;
            max_i = i;
        }
    }
    if(max_d > eps){
        keep[max_i] = true;                             // 最远点必须保留
        dp_recurse(ring, lo, max_i, eps, keep);         // 左半段递归
        dp_recurse(ring, max_i, hi, eps, keep);         // 右半段递归
    }else{
        // 全部在容差内 → 中间点全删
        for(int i = lo + 1; i < hi; i++){
            keep[i] = false;
        }
    }
}


// ============================================================================
// simplify_boundary — Douglas-Peucker 边界简化
// 输入: 有序边界环 + tolerance（像素单位，一般 1.0~2.0）
// 输出: 精简后的顶点序列
// ============================================================================
static std::vector<PixelCoord> simplify_boundary(const std::vector<PixelCoord>& ring, double tolerance){
    if(ring.size() < 3) return ring; // 少于3个点无法简化

    std::vector<bool> keep(ring.size(), true);           // 初始全部保留

    dp_recurse(ring, 0, (int)ring.size() - 1, tolerance, keep);

    std::vector<PixelCoord> simplified;
    for(size_t i = 0; i < ring.size(); i++){
        if(keep[i]) simplified.push_back(ring[i]);
    }
    return simplified;
}

// ============================================================================
// regions_to_geojson — 区域列表 → GeoJSON FeatureCollection 字符串
//
// 流程: extract_boundary → simplify_boundary → 像素转地理坐标 → nlohmann/json
//
// 像素 → 地理:
//   lon = gt[0] + col*gt[1] + row*gt[2]
//   lat = gt[3] + col*gt[4] + row*gt[5]
// ============================================================================
std::string regions_to_geojson(const std::vector<Region>& regions,
                                const double geo_transform[6]) {
    using json = nlohmann::json;

    // 像素坐标 → 地理坐标（经度, 纬度）
    auto pixel_to_geo = [&](int row, int col) -> std::pair<double, double> {
        double lon = geo_transform[0] + col * geo_transform[1] + row * geo_transform[2];
        double lat = geo_transform[3] + col * geo_transform[4] + row * geo_transform[5];
        return {lon, lat};
    };

    json features = json::array();

    for (const auto& region : regions) {
        // ① 提取有序外轮廓
        auto all_rings = extract_boundary(region.pixels);
        if (all_rings.empty()) continue;

        // ② Douglas-Peucker 简化（tolerance=2.0 像素）
        std::vector<std::vector<PixelCoord>> simplified_rings;
        for (auto& ring : all_rings) {
            auto simple = simplify_boundary(ring, 2.0);
            if (simple.size() >= 6) simplified_rings.push_back(std::move(simple));
        }

        // ③ 闭合环：GeoJSON Polygon 要求首尾顶点重合
        for (auto& simple : simplified_rings) {
            if (simple.front() != simple.back())
                simple.push_back(simple.front());
        }

        // ④ 每个环单独生成一个 Feature（不作为洞嵌套）
        for (auto& ring : simplified_rings) {
            json ring_coords = json::array();
            for (auto& p : ring) {
                auto geo = pixel_to_geo(p.row, p.col);
                ring_coords.push_back(json::array({geo.first, geo.second}));
            }
            json coords = json::array({ring_coords});

            features.push_back({
                {"type", "Feature"},
                {"geometry", {
                    {"type", "Polygon"},
                    {"coordinates", coords}
                }},
                {"properties", {
                    {"label", region.label},
                    {"pixel_count", region.pixel_count},
                    {"area_m2", region.are_m2}
                }}
            });
        }
    }

    // FeatureCollection → JSON 字符串
    return json::object({
        {"type", "FeatureCollection"},
        {"features", features}
    }).dump();
}

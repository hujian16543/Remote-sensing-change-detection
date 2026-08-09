# 遥感变化检测平台

基于 CVA（变化向量分析）+ 连通域提取的遥感影像变化检测 Web 平台。

## 技术栈

| 层 | 技术 |
|---|---|
| 前端 | React + TypeScript + Tailwind CSS |
| 后端 | FastAPI + Python |
| 空间引擎 | C++ + GDAL + nanobind |
| 地图 | MapLibre GL JS |

## 项目结构

```
src/
├── core/           C++ 空间引擎（GDAL读写、连通域提取、GeoJSON生成）
├── backend/        FastAPI 后端（CVA检测、文件服务）
└── frontend/       React 前端（影像上传、差异展示）
```

## 快速开始

### 1. 编译 C++ 引擎

```bash
cd src/core
cmake -B build
cmake --build build --config Release
```

### 2. 启动后端

```bash
cd src/backend
pip install fastapi uvicorn numpy pyproj pillow
python -m uvicorn main:app --reload --port 8000
```

### 3. 启动前端

```bash
cd src/frontend
npm install
npm run dev
```

打开 http://localhost:5173，上传两期 GeoTIFF 影像进行变化检测。

## 算法流程

1. **CVA 检测**：计算两期影像的变化向量模，Otsu 自动阈值分割
2. **后处理**：连通域过滤（<30 像素）+ 二值闭运算
3. **边界提取**：Moore 邻域追踪 → Douglas-Peucker 简化
4. **GeoJSON 输出**：像素坐标 → 地理坐标，每个环独立为 Polygon Feature

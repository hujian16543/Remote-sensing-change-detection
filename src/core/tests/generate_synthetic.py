"""生成两期合成 GeoTIFF 影像，模拟洪水变化场景。

before.tif: 256×256 三波段（假彩色：NIR/Red/Green），正常地面
after.tif:  同样尺寸和地理参考，中间区域模拟"洪水淹没"
"""

import numpy as np
import rasterio
from rasterio.transform import from_origin

WIDTH, HEIGHT = 256, 256
OUT_DIR = "."


def make_before() -> np.ndarray:
    """生成灾前影像：植被（高 NIR）+ 中间有一块建筑区（高 Red/Green）"""
    # 三个波段: NIR, Red, Green, 值域 [0, 10000] 模拟 Sentinel-2 L1C DN 值
    rows = np.arange(HEIGHT, dtype=np.float32).reshape(-1, 1)
    cols = np.arange(WIDTH, dtype=np.float32).reshape(1, -1)

    # 背景: 植被光谱（NIR 高 ≈ 4000, Red 低 ≈ 800, Green ≈ 1500）
    nir = np.full((HEIGHT, WIDTH), 3500.0, dtype=np.float32)
    red = np.full((HEIGHT, WIDTH), 600.0, dtype=np.float32)
    green = np.full((HEIGHT, WIDTH), 1200.0, dtype=np.float32)

    # 添加地形渐变（模拟光照）
    gradient = (rows / HEIGHT * 500).astype(np.float32)
    nir += gradient
    red += gradient * 0.3
    green += gradient * 0.5

    # 中间区域：建筑（高反射各波段，NIR 略低）
    cy, cx = HEIGHT // 2, WIDTH // 2
    dist = np.sqrt((rows - cy) ** 2 + (cols - cx) ** 2)
    building_mask = dist < 50
    nir[building_mask] = 2800
    red[building_mask] = 2500
    green[building_mask] = 2200

    # 加一点随机噪声
    rng = np.random.default_rng(42)
    nir += rng.normal(0, 30, (HEIGHT, WIDTH)).astype(np.float32)
    red += rng.normal(0, 30, (HEIGHT, WIDTH)).astype(np.float32)
    green += rng.normal(0, 30, (HEIGHT, WIDTH)).astype(np.float32)

    return np.stack([nir, red, green], axis=0).astype(np.uint16)


def make_after(before: np.ndarray) -> np.ndarray:
    """生成灾后影像：中间建筑区被洪水淹没（NIR 骤降）"""
    after = before.copy().astype(np.float32)

    cy, cx = HEIGHT // 2, WIDTH // 2
    rows = np.arange(HEIGHT, dtype=np.float32).reshape(-1, 1)
    cols = np.arange(WIDTH, dtype=np.float32).reshape(1, -1)
    dist = np.sqrt((rows - cy) ** 2 + (cols - cx) ** 2)

    # 洪水区：NIR 急剧降低（水吸红外），Red/Green 也降低
    flood_mask = dist < 48  # 稍小于建筑区，模拟水位略退
    after[0][flood_mask] *= 0.15  # NIR: 3500 → ~525（水特征）
    after[1][flood_mask] *= 0.4   # Red: 2500 → ~1000
    after[2][flood_mask] *= 0.6   # Green: 2200 → ~1320

    return after.clip(0, 65535).astype(np.uint16)


def write_tiff(path: str, data: np.ndarray) -> None:
    """写三波段 uint16 GeoTIFF，使用 WGS84 / UTM zone 50N 投影"""
    transform = from_origin(
        west=500000.0,  # UTM Easting
        north=4000000.0,  # UTM Northing
        xsize=10.0,       # 10m 像素
        ysize=10.0,
    )
    profile = {
        "driver": "GTiff",
        "height": HEIGHT,
        "width": WIDTH,
        "count": 3,
        "dtype": "uint16",
        "crs": "EPSG:32650",  # WGS84 / UTM zone 50N（武汉市大致位置）
        "transform": transform,
        "compress": "lzw",
    }
    with rasterio.open(path, "w", **profile) as dst:
        dst.write(data)


def main():
    print("生成灾前影像...")
    before = make_before()
    write_tiff(f"{OUT_DIR}/before.tif", before)
    print(f"  → {OUT_DIR}/before.tif  ({WIDTH}×{HEIGHT}×3, uint16)")

    print("生成灾后影像...")
    after = make_after(before)
    write_tiff(f"{OUT_DIR}/after.tif", after)
    print(f"  → {OUT_DIR}/after.tif  ({WIDTH}×{HEIGHT}×3, uint16)")

    # 验证变化区域
    diff = (after.astype(np.float32) - before.astype(np.float32))
    changed_pixels = np.any(np.abs(diff) > 100, axis=0).sum()
    print(f"\n变化像素数: {changed_pixels} / {WIDTH * HEIGHT} ({changed_pixels / (WIDTH * HEIGHT) * 100:.1f}%)")


if __name__ == "__main__":
    main()

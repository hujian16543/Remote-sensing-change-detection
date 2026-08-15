# src/backend/services/detection.py
"""变化检测核心服务：调 C++ 引擎 + CVA 算法"""
import io
import json
import os
import sys
import numpy as np
from PIL import Image
from pyproj import CRS, Transformer

mingw_bin = r"C:\\Users\\Hujian\\DevCode\\msys64\\mingw64\\bin"
build_dir = os.path.normpath(os.path.join(os.path.dirname(__file__),"..","..","..","build"))
if os.name == "nt":
    os.add_dll_directory(mingw_bin)
    os.add_dll_directory(build_dir)
sys.path.insert(0, build_dir)

import _spatial
from detectors.cva import cva_detect
from detectors.postprocessor import postprocess
from schemas.detection import DetectionResponse


def _reproject_geojson(geojson_str: str, src_wkt: str) -> str:
    if not geojson_str:
        return geojson_str
    try:
        src_crs = CRS.from_wkt(src_wkt)
        t = Transformer.from_crs(src_crs, "EPSG:4326", always_xy=True)
        obj = json.loads(geojson_str)
        for feature in obj.get("features", []):
            for ring in feature["geometry"]["coordinates"]:
                for i, (x, y) in enumerate(ring):
                    ring[i] = list(t.transform(x, y))
        return json.dumps(obj)
    except Exception:
        return geojson_str


def _compute_image_corners(geo: list[float], w: int, h: int, src_wkt: str) -> list[list[float]]:
    corners_src = [
        (geo[0], geo[3]),
        (geo[0] + w * geo[1], geo[3] + w * geo[4]),
        (geo[0] + w * geo[1] + h * geo[2], geo[3] + w * geo[4] + h * geo[5]),
        (geo[0] + h * geo[2], geo[3] + h * geo[5]),
    ]
    t = Transformer.from_crs(CRS.from_wkt(src_wkt), "EPSG:4326", always_xy=True)
    return [list(t.transform(x, y)) for x, y in corners_src]


def _save_rgb_png(arr: np.ndarray, mask: np.ndarray | None, path: str) -> None:
    """numpy (bands,H,W) → RGB PNG，可选叠加红色 mask"""
    rgb = arr[:3].astype(np.float32)
    for b in range(3):
        band = rgb[b]
        lo, hi = np.percentile(band, 2), np.percentile(band, 98)
        if hi - lo < 1e-6: hi = lo + 1
        rgb[b] = np.clip((band - lo) / (hi - lo) * 255, 0, 255)
    img_arr = np.transpose(rgb, (1, 2, 0)).astype(np.uint8)
    img = Image.fromarray(img_arr, mode='RGB')

    # 叠加红色 mask（如果提供）
    if mask is not None:
        overlay = Image.new('RGBA', img.size, (255, 0, 0, 100))
        img = img.convert('RGBA')
        mask_img = Image.fromarray((mask * 255).astype(np.uint8)).resize(img.size, Image.NEAREST)
        overlay.putalpha(mask_img)
        img = Image.alpha_composite(img, overlay)
        img = img.convert('RGB')

    img.save(path, format='PNG')


def run_detection(before_path: str, after_path: str) -> DetectionResponse:
    before, w, h, bands, geo, proj = _spatial.read_raster(before_path)
    after, *_ = _spatial.read_raster(after_path)

    job_dir = os.path.dirname(before_path)
    job_id = os.path.basename(before_path).replace('_before.tif', '')

    # png 保存路径
    before_png = os.path.join(job_dir, f"{job_id}_before.png")
    after_png = os.path.join(job_dir, f"{job_id}_after.png")
    diff_png = os.path.join(job_dir, f"{job_id}_diff.png")

    # 检测
    threshold, change_mask = cva_detect(before, after)
    clean_mask = postprocess(change_mask)

    # 生成三张图：前、后、差异（后 + 红色变化覆盖）
    _save_rgb_png(before, None, before_png)
    _save_rgb_png(after, None, after_png)
    _save_rgb_png(after, clean_mask, diff_png)

    corners = _compute_image_corners(geo, w, h, proj)

    clean_u8 = clean_mask.astype(np.uint8)
    geojson_raw = _spatial.mask_to_geojson(clean_u8, geo)
    geojson = _reproject_geojson(geojson_raw, proj)

    changed = int(clean_mask.sum())
    total = int(clean_mask.size)

    return DetectionResponse(
        change_pixels=changed,
        total_pixels=total,
        change_rate=changed / total if total > 0 else 0.0,
        threshold=float(threshold),
        geojson=geojson,
        image_before_url=f"/api/image/{job_id}_before.png",
        image_after_url=f"/api/image/{job_id}_after.png",
        image_diff_url=f"/api/image/{job_id}_diff.png",
        image_corners=corners,
    )

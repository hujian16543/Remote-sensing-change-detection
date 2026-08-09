"""CVA 变化检测端到端测试: 读两期 → 检测 → 写 mask → 读回验证"""
import sys
import os
import numpy as np

# DLL 搜索路径: MinGW 运行时 + 编译产物
mingw_bin = r"C:\\Users\\Hujian\\DevCode\\msys64\\mingw64\\bin"
build_dir = os.path.normpath(os.path.join(os.path.dirname(__file__),"..","..","..","build"))
os.add_dll_directory(mingw_bin)
os.add_dll_directory(build_dir)

# Python import 路径
sys.path.insert(0, build_dir)
sys.path.insert(0, os.path.join(os.path.dirname(__file__),"..","..","backend"))

import _spatial
from detectors.cva import cva_detect

# 读两期影像
tif_before_path = os.path.normpath(os.path.join(os.path.dirname(__file__),"..","..","core","tests","before.tif"))
tif_after_path = os.path.normpath(os.path.join(os.path.dirname(__file__),"..","..","core","tests","after.tif"))
before, *_, geo, proj = _spatial.read_raster(tif_before_path)
after,*_ = _spatial.read_raster(tif_after_path)

# CVA 检测
threshold, change_mask = cva_detect(before, after) #获得的change_mask为Bool类型，True为变化的像素
changed = change_mask.sum()
total = change_mask.size
print(f"变化像素{changed}/{total} = {changed/total:.2%}")
print(f"阈值{threshold:.2f}")

# 写 mask 为 GeoTIFF
_spatial.write_raster(os.path.normpath(os.path.join(os.path.dirname(__file__),"..","..","core","tests","change_mask.tif")), change_mask.astype(np.uint8), geo, proj)

# 读回验证
changed_mask,*_ = _spatial.read_raster(os.path.normpath(os.path.join(os.path.dirname(__file__),"..","..","core","tests","change_mask.tif")))
print(changed_mask.shape)
print(changed_mask[0, 120:135, 120:135])
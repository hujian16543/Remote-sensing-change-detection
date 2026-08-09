import sys
import os

mingw_bin = r"C:\\Users\\Hujian\\DevCode\\msys64\\mingw64\\bin"
build_dir = os.path.join(os.path.dirname(__file__),"..","..","..","build")
build_dir = os.path.normpath(build_dir)

os.add_dll_directory(mingw_bin)
os.add_dll_directory(build_dir)

sys.path.insert(0, build_dir)
import _spatial

tif_before_path = os.path.join(os.path.dirname(__file__),"before.tif")
tif_after_path = os.path.join(os.path.dirname(__file__),"after.tif")

before, w, h, count,*_ = _spatial.read_raster(tif_before_path)
after,*_ = _spatial.read_raster(tif_after_path)

print(before.dtype)
import numpy as np
nir_diff = after[0].astype(float) - before[0].astype(float)
print(f"NIR最大下降：{nir_diff.min():.0f},最大上升：{nir_diff.max():.0f}")
print(nir_diff)
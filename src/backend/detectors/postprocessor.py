import numpy as np
from scipy.ndimage import label, binary_closing

def postprocess(mask: np.ndarray, min_size: int = 30):
    """
    mask: shape (H, W), dtype bool
    返回： shape (H, W), dtype bool
    min_size: 最小连通区域的像素数
    """
    # 连通区域标记
    label_mask, num_labels = label(mask)

    # 统计各标签像素数
    counts = np.bincount(label_mask.ravel())

    # 保留大块
    keep = counts > min_size
    keep[0] = 0
    clean = keep[label_mask]
    clean = binary_closing(clean, structure=np.ones((3,3)),iterations=1)
    print(f"[DEBUG] 后处理前: {int(mask.sum())}, 后: {int(clean.sum())}")
    return clean

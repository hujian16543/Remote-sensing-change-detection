import numpy as np
"""CVA (Change Vector Analysis) 变化检测算法"""
def cva_detect(before: np.ndarray, after: np.ndarray) -> np.ndarray:
    """
      参数:
          before, after: shape (bands, H, W), dtype uint16
      返回:
          change_mask: shape (H, W), dtype bool (True = 变化像素)
    """
    before_f = before.astype(np.float64)
    after_f = after.astype(np.float64)

    delta = after_f - before_f
    magnitude = np.sqrt(np.sum(delta ** 2, axis=0))
    threshold = _otsu(magnitude)
    return threshold,magnitude > threshold

def _histogram(data: np.ndarray, bins: int = 256) -> tuple[np.ndarray, np.ndarray]:
    """
    手动算直方图（不加 scipy/numpy.histogram 依赖）
    返回: (bin_edges, counts)
    """ 
    vmin, vmax = data.min(), data.max()
    bin_edges = np.linspace(vmin, vmax, bins + 1)
    bin_width = bin_edges[1] - bin_edges[0]
    indices = np.clip(((data-vmin)/bin_width).astype(np.int64),0,bins-1)

    counts = np.bincount(indices.ravel(), minlength=bins)
    return bin_edges, counts.astype(np.float64)

def _otsu(data: np.ndarray) -> float:
    """
    Otsu 二分类阈值，最大化类间方差。
    数学: 遍历每个候选阈值，计算 σ²_within(t) = w₀σ₀² + w₁σ₁²
        等价于最大化 σ²_between(t)
    """
    bin_edges,counts = _histogram(data, bins=256)
    bin_centers = (bin_edges[:-1] + bin_edges[1:])/2
    total = counts.sum()
    if total == 0: return 0.0

    sum_all = (bin_centers * counts).sum()
    w_b = 0.0
    sum_b = 0.0
    max_variance = 0.0
    best_threshold =0.0

    for i in range(256):
        w_b +=counts[i]
        if w_b == 0: continue
        w_f = total - w_b
        if w_f == 0: break

        sum_b += bin_centers[i] * counts[i]
        mean_b = sum_b / w_b
        mean_f = (sum_all - sum_b) / w_f
        variance = w_b * w_f * (mean_b - mean_f) ** 2
        if variance > max_variance:
            max_variance = variance
            best_threshold = bin_centers[i]

        return best_threshold
    

    #缺点，格式不灵通，只可以256*256
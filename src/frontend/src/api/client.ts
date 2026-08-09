import type { DetectionResult } from '@/types/detection'

const BASE = '/api'

/** 上传两期影像，运行变化检测 */
export async function detectChange(
  before: File,
  after: File,
): Promise<DetectionResult> {
  const fd = new FormData()
  fd.append('before', before)
  fd.append('after', after)

  const res = await fetch(`${BASE}/detect`, { method: 'POST', body: fd })

  if (!res.ok) {
    let msg = `请求失败 (HTTP ${res.status})`
    try {
      const j = await res.json()
      if (j.detail) msg = String(j.detail)
    } catch { /* 解析不了就用默认 msg */ }
    throw new Error(msg)
  }

  return res.json()
}

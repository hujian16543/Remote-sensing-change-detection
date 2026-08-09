import type { DetectionResult } from '@/types/detection'

interface ResultPanelProps {
  result: DetectionResult
}

export default function ResultPanel({ result }: ResultPanelProps) {
  const rate = (result.change_rate * 100).toFixed(2)

  return (
    <div className="rounded-lg border border-gray-200 bg-white p-4">
      <h3 className="mb-3 text-sm font-semibold text-gray-800">检测结果</h3>

      {result.image_before_url && result.image_after_url && result.image_diff_url && (
        <div className="mb-3 space-y-2">
          <div>
            <p className="text-xs text-gray-500 mb-1">前时相 (before)</p>
            <img src={result.image_before_url} alt="前时相" className="w-full rounded border" />
          </div>
          <div>
            <p className="text-xs text-gray-500 mb-1">后时相 (after)</p>
            <img src={result.image_after_url} alt="后时相" className="w-full rounded border" />
          </div>
          <div>
            <p className="text-xs text-gray-500 mb-1">变化检测 (diff — 红色=变化)</p>
            <img src={result.image_diff_url} alt="变化检测" className="w-full rounded border" />
          </div>
        </div>
      )}

      <div className="space-y-2 text-sm">
        <Row label="变化像素" value={result.change_pixels.toLocaleString()} />
        <Row label="总像素" value={result.total_pixels.toLocaleString()} />
        <Row label="变化率" value={`${rate}%`} highlight />
        <Row label="Otsu 阈值" value={result.threshold.toFixed(4)} />
      </div>
    </div>
  )
}

function Row({ label, value, highlight }: { label: string; value: string; highlight?: boolean }) {
  return (
    <div className="flex justify-between">
      <span className="text-gray-500">{label}</span>
      <span className={highlight ? 'font-semibold text-red-600' : 'text-gray-800'}>
        {value}
      </span>
    </div>
  )
}

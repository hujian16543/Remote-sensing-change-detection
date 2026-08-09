export default function Legend() {
  return (
    <div className="rounded-lg border border-gray-200 bg-white p-3 text-xs shadow">
      <div className="flex items-center gap-2">
        <span className="inline-block h-3 w-3 rounded-sm" style={{ background: 'rgba(239,68,68,0.5)', border: '1px solid #b91c1c' }} />
        <span className="text-gray-700">变化区域 (CVA)</span>
      </div>
    </div>
  )
}

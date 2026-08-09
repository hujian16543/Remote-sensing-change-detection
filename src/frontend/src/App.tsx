import { useState } from 'react'
import UploadPanel from '@/components/UploadPanel'
import DetectionButton from '@/components/DetectionButton'
import ResultPanel from '@/components/ResultPanel'
import { useDetection } from '@/hooks/useDetection'
import { AlertCircle } from 'lucide-react'

export default function App() {
  const [before, setBefore] = useState<File | null>(null)
  const [after, setAfter] = useState<File | null>(null)
  const { status, result, error, detect, reset } = useDetection()

  return (
    <div className="flex h-full w-full bg-gray-100">
      {/* 主区域：结果展示 */}
      <div className="flex-1 overflow-y-auto p-6">
        <div className="mx-auto max-w-4xl">
          {status === 'success' && result && <ResultPanel result={result} />}

          {status === 'success' && (
            <button
              className="mt-4 rounded border border-gray-300 bg-white px-4 py-2 text-sm text-gray-600 hover:bg-gray-50"
              onClick={reset}
            >
              重新检测
            </button>
          )}
        </div>
      </div>

      {/* 侧边栏 */}
      <div className="w-80 border-l border-gray-200 bg-white p-4 shadow-lg">
        <div className="space-y-4">
          <UploadPanel before={before} after={after} onBefore={setBefore} onAfter={setAfter} />

          <DetectionButton
            disabled={!before || !after}
            loading={status === 'loading'}
            onClick={() => before && after && detect(before, after)}
          />

          {status === 'error' && error && (
            <div className="flex items-start gap-2 rounded border border-red-200 bg-red-50 px-3 py-2 text-sm text-red-700">
              <AlertCircle size={16} className="mt-0.5 shrink-0" />
              <span>{error}</span>
            </div>
          )}
        </div>
      </div>
    </div>
  )
}

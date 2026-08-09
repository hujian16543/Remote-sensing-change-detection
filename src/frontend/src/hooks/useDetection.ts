import { useState, useCallback } from 'react'
import type { DetectionResult } from '@/types/detection'
import { detectChange } from '@/api/client'

type Status = 'idle' | 'loading' | 'success' | 'error'

interface UseDetection {
  status: Status
  result: DetectionResult | null
  error: string | null
  detect: (before: File, after: File) => Promise<void>
  reset: () => void
}

/** 变化检测业务流程状态管理 */
export function useDetection(): UseDetection {
  const [status, setStatus] = useState<Status>('idle')
  const [result, setResult] = useState<DetectionResult | null>(null)
  const [error, setError] = useState<string | null>(null)

  const detect = useCallback(async (before: File, after: File) => {
    setStatus('loading')
    setError(null)
    setResult(null)
    try {
      const data = await detectChange(before, after)
      setResult(data)
      setStatus('success')
    } catch (e) {
      setError(e instanceof Error ? e.message : '未知错误')
      setStatus('error')
    }
  }, [])

  const reset = useCallback(() => {
    setStatus('idle')
    setResult(null)
    setError(null)
  }, [])

  return { status, result, error, detect, reset }
}

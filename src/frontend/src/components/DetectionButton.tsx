import { Loader2, Search } from 'lucide-react'

interface DetectionButtonProps {
  disabled: boolean
  loading: boolean
  onClick: () => void
}

export default function DetectionButton({ disabled, loading, onClick }: DetectionButtonProps) {
  return (
    <button
      className="flex w-full items-center justify-center gap-2 rounded bg-blue-600 px-4 py-2.5 text-sm font-medium text-white
                 hover:bg-blue-700 disabled:cursor-not-allowed disabled:opacity-50 transition-colors"
      disabled={disabled || loading}
      onClick={onClick}
    >
      {loading ? (
        <Loader2 size={16} className="animate-spin" />
      ) : (
        <Search size={16} />
      )}
      {loading ? '检测中…' : '开始检测'}
    </button>
  )
}

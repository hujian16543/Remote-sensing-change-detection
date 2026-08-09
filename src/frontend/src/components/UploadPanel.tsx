import { useCallback } from 'react'
import { useDropzone } from 'react-dropzone'
import { Upload, X } from 'lucide-react'

interface UploadPanelProps {
  before: File | null
  after: File | null
  onBefore: (f: File | null) => void
  onAfter: (f: File | null) => void
}

function FileSlot({
  label,
  file,
  onChange,
}: {
  label: string
  file: File | null
  onChange: (f: File | null) => void
}) {
  const onDrop = useCallback(
    (accepted: File[]) => {
      if (accepted.length) onChange(accepted[0])
    },
    [onChange],
  )

  const { getRootProps, getInputProps, isDragActive } = useDropzone({
    onDrop,
    accept: { 'image/tiff': ['.tif', '.tiff'] },
    maxFiles: 1,
  })

  return (
    <div>
      <p className="text-sm font-medium mb-1 text-gray-700">{label}</p>
      {file ? (
        <div className="flex items-center justify-between rounded border border-gray-300 bg-gray-50 px-3 py-2 text-sm">
          <span className="truncate" title={file.name}>
            {file.name}
          </span>
          <button
            className="ml-1 text-gray-400 hover:text-red-500"
            onClick={() => onChange(null)}
            title="清除"
          >
            <X size={14} />
          </button>
        </div>
      ) : (
        <div
          {...getRootProps()}
          className={`cursor-pointer rounded border-2 border-dashed px-3 py-4 text-center text-sm transition-colors
            ${isDragActive ? 'border-blue-400 bg-blue-50 text-blue-600' : 'border-gray-300 text-gray-400 hover:border-gray-400'}`}
        >
          <input {...getInputProps()} />
          <Upload size={18} className="mx-auto mb-1" />
          <span>拖拽或点击选择 .tif 文件</span>
        </div>
      )}
    </div>
  )
}

export default function UploadPanel({ before, after, onBefore, onAfter }: UploadPanelProps) {
  return (
    <div className="space-y-3">
      <FileSlot label="前时相影像 (before)" file={before} onChange={onBefore} />
      <FileSlot label="后时相影像 (after)" file={after} onChange={onAfter} />
    </div>
  )
}

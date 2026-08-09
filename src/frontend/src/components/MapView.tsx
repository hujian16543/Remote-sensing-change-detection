import { useRef, useEffect } from 'react'
import maplibregl from 'maplibre-gl'
import type { FeatureCollection } from 'maplibre-gl'
import { fromUrl } from 'geotiff'
import { computeBounds } from '@/lib/geojson'

interface Props {
  geojson: FeatureCollection | null
  imageAfterUrl: string | null
  imageCorners: [number, number][] | null
}

export default function MapView({ geojson, imageAfterUrl, imageCorners }: Props) {
  const containerRef = useRef<HTMLDivElement>(null)
  const mapRef = useRef<maplibregl.Map | null>(null)

  // 初始化地图（空白底图）
  useEffect(() => {
    if (!containerRef.current || mapRef.current) return
    const map = new maplibregl.Map({
      container: containerRef.current,
      style: { version: 8, sources: {}, layers: [{ id: 'bg', type: 'background', paint: { 'background-color': '#111' } }] },
      center: [116.4, 39.9],
      zoom: 4,
    })
    mapRef.current = map
    return () => { map.remove(); mapRef.current = null }
  }, [])

  // TIF 影像图层
  useEffect(() => {
    const map = mapRef.current
    if (!map || !imageAfterUrl || !imageCorners) return

    const load = async () => {
      const tiff = await fromUrl(imageAfterUrl)
      const img = await tiff.getImage()
      const w = img.getWidth()
      const h = img.getHeight()
      const [r, g, b] = await img.readRasters({ samples: [0, 1, 2] }) as Float32Array[]

      // 2%-98% 拉伸
      const stretch = (data: Float32Array) => {
        const sorted = new Float32Array(data).sort()
        const lo = sorted[Math.floor(sorted.length * 0.02)]
        const hi = sorted[Math.floor(sorted.length * 0.98)]
        const range = hi - lo || 1
        return data.map(v => Math.round(Math.max(0, Math.min(1, (v - lo) / range)) * 255))
      }
      const [r8, g8, b8] = [stretch(r), stretch(g), stretch(b)]

      // Canvas → data URL
      const canvas = document.createElement('canvas')
      canvas.width = w; canvas.height = h
      const ctx = canvas.getContext('2d')!
      const imgData = ctx.createImageData(w, h)
      for (let i = 0; i < w * h; i++) {
        imgData.data[i * 4] = r8[i]
        imgData.data[i * 4 + 1] = g8[i]
        imgData.data[i * 4 + 2] = b8[i]
        imgData.data[i * 4 + 3] = 255
      }
      ctx.putImageData(imgData, 0, 0)

      if (map.getLayer('raster-layer')) map.removeLayer('raster-layer')
      if (map.getSource('tif-image')) map.removeSource('tif-image')
      map.addSource('tif-image', { type: 'image', url: canvas.toDataURL(), coordinates: imageCorners })
      map.addLayer({ id: 'raster-layer', type: 'raster', source: 'tif-image' })

      // fitBounds
      const lngs = imageCorners.map(c => c[0])
      const lats = imageCorners.map(c => c[1])
      map.fitBounds([[Math.min(...lngs), Math.min(...lats)], [Math.max(...lngs), Math.max(...lats)]], { padding: 40, maxZoom: 18 })
    }

    if (map.loaded()) load()
    else map.once('load', load)
  }, [imageAfterUrl, imageCorners])

  // 变化多边形图层（在最上层）
  useEffect(() => {
    const map = mapRef.current
    if (!map || !map.loaded() || !geojson?.features?.length) return

    try { if (map.getLayer('change-fill')) map.removeLayer('change-fill') } catch { /* */ }
    try { if (map.getSource('changes')) map.removeSource('changes') } catch { /* */ }

    map.addSource('changes', { type: 'geojson', data: geojson })
    // fill-extrusion 渲染在 raster 之上（fill 在 raster 之下）
    map.addLayer({
      id: 'change-fill',
      type: 'fill-extrusion',
      source: 'changes',
      paint: {
        'fill-extrusion-color': '#ff0000',
        'fill-extrusion-opacity': 0.5,
        'fill-extrusion-height': 0,
      },
    })
  }, [geojson])

  return <div ref={containerRef} className="h-full" />
}

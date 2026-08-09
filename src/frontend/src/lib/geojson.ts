import type { FeatureCollection } from 'maplibre-gl'
import type { LngLatBoundsLike } from 'maplibre-gl'

/**
 * 解析后端返回的 GeoJSON 字符串 → FeatureCollection
 * 后端 geojson 字段是 string 类型, 必须 JSON.parse 才能给 MapLibre 用
 */
export function parseGeojson(raw: string | null): FeatureCollection | null {
  if (!raw) return null
  try {
    const obj = JSON.parse(raw)
    if (obj?.type === 'FeatureCollection' && Array.isArray(obj.features)) {
      return obj as FeatureCollection
    }
    return null
  } catch {
    return null
  }
}

/** 遍历 FeatureCollection 所有多边形坐标，算出包围盒 */
export function computeBounds(fc: FeatureCollection): LngLatBoundsLike | null {
  let minLng = Infinity, minLat = Infinity, maxLng = -Infinity, maxLat = -Infinity
  for (const f of fc.features) {
    const geom = f.geometry
    if (geom?.type !== 'Polygon') continue
    for (const ring of geom.coordinates) {
      for (const [lng, lat] of ring) {
        if (lng < minLng) minLng = lng
        if (lng > maxLng) maxLng = lng
        if (lat < minLat) minLat = lat
        if (lat > maxLat) maxLat = lat
      }
    }
  }
  if (!isFinite(minLng)) return null
  return [
    [minLng, minLat],
    [maxLng, maxLat],
  ]
}

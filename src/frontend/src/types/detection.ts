/** 后端 DetectionResponse 对应的前端类型 */
export interface DetectionResult {
  change_pixels: number
  total_pixels: number
  change_rate: number
  threshold: number
  geojson: string | null
  image_before_url: string | null
  image_after_url: string | null
  image_diff_url: string | null
  image_corners: [number, number][] | null
  status: string
}

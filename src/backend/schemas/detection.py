from pydantic import BaseModel, Field

class DetectionRequest(BaseModel):
    before: str = Field(..., description="前影像文件路径")
    after: str = Field(..., description="后影像文件路径")

class DetectionResponse(BaseModel):
    change_pixels: int = Field(..., description="变化像素数量")
    total_pixels: int = Field(..., description="总像素数量")
    change_rate: float = Field(..., description="变化率")
    threshold: float = Field(..., description="阈值")
    geojson: str | None = Field(default=None, description="变化检测结果的 GeoJSON 表示")
    image_before_url: str | None = Field(default=None)
    image_after_url: str | None = Field(default=None)
    image_diff_url: str | None = Field(default=None)
    image_corners: list[list[float]] | None = Field(default=None)
    status: str = Field(default="success")

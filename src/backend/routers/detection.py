"""
Detection routes — 变化检测API路由
POST /api/detect — 接收两期影像文件 → 运行检测 → 返回结果
GET  /api/image/{filename} — 提供上传文件服务
"""

import os
import uuid
from fastapi import APIRouter, HTTPException, UploadFile, File
from fastapi.responses import FileResponse
from config import UPLOAD_DIR
from schemas.detection import DetectionResponse
from services.detection import run_detection

router = APIRouter()
ALLOWED_EXT = {".tif", ".tiff", ".png"}

@router.post("/detect", response_model=DetectionResponse)
async def detection(
    before: UploadFile = File(...),
    after: UploadFile = File(...),
):
    """接收两期影像文件，运行 CVA 变化检测"""
    for f in (before, after):
        ext = os.path.splitext(f.filename or "")[1].lower()
        if ext not in ALLOWED_EXT:
            raise HTTPException(status_code=400, detail=f"不支持的文件类型: {f.filename}")

    os.makedirs(UPLOAD_DIR, exist_ok=True)
    job_id = uuid.uuid4().hex
    before_path = os.path.join(UPLOAD_DIR, f"{job_id}_before.tif")
    after_path = os.path.join(UPLOAD_DIR, f"{job_id}_after.tif")

    try:
        for f, path in ((before, before_path), (after, after_path)):
            with open(path, "wb") as out:
                while chunk := await f.read(1024 * 1024):
                    out.write(chunk)

        return run_detection(before_path, after_path)

    except Exception as e:
        raise HTTPException(status_code=500, detail=str(e))


@router.get("/image/{filename}")
async def serve_image(filename: str):
    """提供上传文件的静态访问"""
    path = os.path.join(UPLOAD_DIR, filename)
    if not os.path.isfile(path):
        raise HTTPException(status_code=404)
    return FileResponse(path)

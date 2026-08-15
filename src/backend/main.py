"""遥感变化检测平台 — FastAPI 入口"""
import os
import sys

mingw_bin = r"C:\\Users\\Hujian\\DevCode\\msys64\\mingw64\\bin"
build_dir = os.path.normpath(os.path.join(os.path.dirname(__file__),"..","..","build"))
if os.name == "nt":
    os.add_dll_directory(mingw_bin)
    os.add_dll_directory(build_dir)
sys.path.insert(0, build_dir)

from fastapi import FastAPI
from fastapi.middleware.cors import CORSMiddleware
from routers.detection import router as detection_router
from config import PORT

app = FastAPI(
    title="遥感变化检测平台",
    description="CVA 变化检测API",
    version="0.1.0",
)

# CORS — 允许前端跨域请求
app.add_middleware(
    CORSMiddleware,
    allow_origins=["*"],
    allow_credentials=True,
    allow_methods=["*"],
    allow_headers=["*"],
)

app.include_router(detection_router, prefix="/api", tags=["Detection"])

@app.get("/")
async def root():
    return {"message": "遥感变化检测平台 API", "version": "0.1.0"}

if __name__ == "__main__":
    import uvicorn
    uvicorn.run("main:app", port=PORT, reload=True)

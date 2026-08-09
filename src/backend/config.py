# src/backend/config.py
"""应用配置（全局常量）"""
import os

ROOT_DIR = os.path.normpath(os.path.join(os.path.dirname(__file__), "..", ".."))

UPLOAD_DIR = os.path.join(ROOT_DIR, "data","uploads")
OUTPUT_DIR = os.path.join(ROOT_DIR, "data","outputs")
PORT = 8000
MAX_UPLOAD_SIZE = 500 * 1024 * 1024

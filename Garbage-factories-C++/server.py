#!/usr/bin/env python3
"""
AI视频处理系统后端服务器
支持HTTP API和WebSocket通信
"""

import asyncio
import json
import os
import sys
import uuid
import time
import threading
from datetime import datetime
from pathlib import Path
from typing import Dict, List, Optional, Any
import logging

# Web server imports
from aiohttp import web, WSMsgType
import aiohttp_cors
import aiofiles

# System monitoring imports
import psutil
import platform

# Video processing imports
import cv2
import subprocess
import tempfile

# Configure logging
logging.basicConfig(
    level=logging.INFO,
    format='%(asctime)s - %(name)s - %(levelname)s - %(message)s'
)
logger = logging.getLogger(__name__)

class TaskManager:
    """任务管理器，处理视频处理任务的生命周期"""
    
    def __init__(self):
        self.tasks: Dict[str, Dict[str, Any]] = {}
        self.task_queue: List[str] = []
        self.active_tasks: List[str] = []
        self.completed_tasks: List[str] = []
        self.failed_tasks: List[str] = []
        self.workers = 4
        self.max_queue_size = 20
        
        # 启动任务处理线程
        self.processing_thread = threading.Thread(target=self._process_tasks, daemon=True)
        self.processing_thread.start()
    
    def submit_task(self, task_data: Dict[str, Any]) -> str:
        """提交新任务"""
        if len(self.task_queue) >= self.max_queue_size:
            raise Exception("任务队列已满")
        
        task_id = str(uuid.uuid4())
        task = {
            'id': task_id,
            'status': 'queued',
            'created_at': datetime.now().isoformat(),
            'updated_at': datetime.now().isoformat(),
            'progress': 0,
            'current_stage': '等待处理',
            'processed_frames': 0,
            'total_frames': 0,
            'error': None,
            **task_data
        }
        
        self.tasks[task_id] = task
        self.task_queue.append(task_id)
        
        logger.info(f"Task {task_id} submitted, queue size: {len(self.task_queue)}")
        return task_id
    
    def get_task_status(self, task_id: str) -> Optional[Dict[str, Any]]:
        """获取任务状态"""
        return self.tasks.get(task_id)
    
    def get_all_tasks(self) -> List[Dict[str, Any]]:
        """获取所有任务"""
        return list(self.tasks.values())
    
    def cancel_task(self, task_id: str) -> bool:
        """取消任务"""
        if task_id in self.tasks:
            task = self.tasks[task_id]
            if task['status'] in ['queued', 'processing']:
                task['status'] = 'cancelled'
                task['updated_at'] = datetime.now().isoformat()
                
                # 从队列中移除
                if task_id in self.task_queue:
                    self.task_queue.remove(task_id)
                if task_id in self.active_tasks:
                    self.active_tasks.remove(task_id)
                
                logger.info(f"Task {task_id} cancelled")
                return True
        return False
    
    def _process_tasks(self):
        """任务处理主循环"""
        while True:
            try:
                # 检查是否有任务需要处理
                if self.task_queue and len(self.active_tasks) < self.workers:
                    task_id = self.task_queue.pop(0)
                    self.active_tasks.append(task_id)
                    
                    # 启动处理线程
                    threading.Thread(
                        target=self._process_single_task,
                        args=(task_id,),
                        daemon=True
                    ).start()
                
                time.sleep(1)  # 每秒检查一次
                
            except Exception as e:
                logger.error(f"Error in task processing loop: {e}")
    
    def _process_single_task(self, task_id: str):
        """处理单个任务"""
        try:
            task = self.tasks[task_id]
            task['status'] = 'processing'
            task['updated_at'] = datetime.now().isoformat()
            task['current_stage'] = '提取视频帧'
            
            logger.info(f"Starting processing task {task_id}")
            
            # 阶段1: 提取视频帧
            self._extract_frames(task)
            
            # 阶段2: AI处理
            task['current_stage'] = 'AI处理中'
            self._ai_processing(task)
            
            # 阶段3: 合成视频
            task['current_stage'] = '合成视频'
            self._compose_video(task)
            
            # 任务完成
            task['status'] = 'completed'
            task['progress'] = 100
            task['updated_at'] = datetime.now().isoformat()
            task['current_stage'] = '处理完成'
            
            self.active_tasks.remove(task_id)
            self.completed_tasks.append(task_id)
            
            logger.info(f"Task {task_id} completed successfully")
            
        except Exception as e:
            logger.error(f"Task {task_id} failed: {e}")
            
            task = self.tasks[task_id]
            task['status'] = 'failed'
            task['error'] = str(e)
            task['updated_at'] = datetime.now().isoformat()
            task['current_stage'] = '处理失败'
            
            if task_id in self.active_tasks:
                self.active_tasks.remove(task_id)
            self.failed_tasks.append(task_id)
    
    def _extract_frames(self, task: Dict[str, Any]):
        """提取视频帧"""
        try:
            # 创建临时目录
            temp_dir = tempfile.mkdtemp()
            frames_dir = os.path.join(temp_dir, 'frames')
            os.makedirs(frames_dir)
            
            # 保存上传的视频文件
            video_path = os.path.join(temp_dir, 'input.mp4')
            with open(video_path, 'wb') as f:
                f.write(task['video_data'])
            
            # 使用FFmpeg提取帧
            cmd = [
                'ffmpeg', '-i', video_path,
                '-vf', f'fps={task.get("frameRate", 30)}',
                os.path.join(frames_dir, 'frame_%06d.png')
            ]
            
            result = subprocess.run(cmd, capture_output=True, text=True)
            if result.returncode != 0:
                raise Exception(f"FFmpeg error: {result.stderr}")
            
            # 计算总帧数
            frame_files = [f for f in os.listdir(frames_dir) if f.endswith('.png')]
            task['total_frames'] = len(frame_files)
            task['frames_dir'] = frames_dir
            task['temp_dir'] = temp_dir
            
            logger.info(f"Extracted {len(frame_files)} frames for task {task['id']}")
            
        except Exception as e:
            raise Exception(f"Frame extraction failed: {e}")
    
    def _ai_processing(self, task: Dict[str, Any]):
        """AI处理帧"""
        try:
            frames_dir = task['frames_dir']
            processed_dir = os.path.join(task['temp_dir'], 'processed')
            os.makedirs(processed_dir)
            
            frame_files = sorted([f for f in os.listdir(frames_dir) if f.endswith('.png')])
            total_frames = len(frame_files)
            
            for i, frame_file in enumerate(frame_files):
                if task.get('status') == 'cancelled':
                    return
                
                input_path = os.path.join(frames_dir, frame_file)
                output_path = os.path.join(processed_dir, frame_file)
                
                # 模拟AI处理（实际项目中这里会调用AI模型）
                self._simulate_ai_process(input_path, output_path, task)
                
                # 更新进度
                task['processed_frames'] = i + 1
                task['progress'] = int((i + 1) / total_frames * 100)
                task['updated_at'] = datetime.now().isoformat()
                
                # 每10帧更新一次，避免过于频繁
                if i % 10 == 0:
                    logger.info(f"Task {task['id']}: processed {i + 1}/{total_frames} frames")
            
            task['processed_dir'] = processed_dir
            
        except Exception as e:
            raise Exception(f"AI processing failed: {e}")
    
    def _simulate_ai_process(self, input_path: str, output_path: str, task: Dict[str, Any]):
        """模拟AI处理（实际项目中替换为真实的AI模型调用）"""
        processing_type = task.get('processingType', 'style_transfer')
        
        if processing_type == 'sketch':
            # 模拟素描效果处理
            import cv2
            import numpy as np
            
            img = cv2.imread(input_path)
            if img is not None:
                # 简单的边缘检测模拟素描效果
                gray = cv2.cvtColor(img, cv2.COLOR_BGR2GRAY)
                edges = cv2.Canny(gray, 50, 150)
                sketch = cv2.cvtColor(edges, cv2.COLOR_GRAY2BGR)
                cv2.imwrite(output_path, sketch)
            else:
                # 如果读取失败，直接复制
                import shutil
                shutil.copy(input_path, output_path)
        else:
            # 其他处理类型，暂时直接复制
            import shutil
            shutil.copy(input_path, output_path)
        
        # 模拟处理时间
        time.sleep(0.1)
    
    def _compose_video(self, task: Dict[str, Any]):
        """合成视频"""
        try:
            processed_dir = task['processed_dir']
            output_path = os.path.join(task['temp_dir'], 'output.mp4')
            
            # 使用FFmpeg合成视频
            cmd = [
                'ffmpeg', '-y',
                '-framerate', str(task.get('frameRate', 30)),
                '-i', os.path.join(processed_dir, 'frame_%06d.png'),
                '-c:v', 'libx264',
                '-pix_fmt', 'yuv420p',
                output_path
            ]
            
            result = subprocess.run(cmd, capture_output=True, text=True)
            if result.returncode != 0:
                raise Exception(f"FFmpeg error: {result.stderr}")
            
            # 读取输出文件
            with open(output_path, 'rb') as f:
                task['output_data'] = f.read()
            
            task['output_path'] = output_path
            
        except Exception as e:
            raise Exception(f"Video composition failed: {e}")

class WebServer:
    """Web服务器，提供HTTP API和WebSocket支持"""
    
    def __init__(self):
        self.app = web.Application()
        self.task_manager = TaskManager()
        self.websockets = []
        self.setup_routes()
        self.setup_cors()
    
    def setup_routes(self):
        """设置路由"""
        self.app.router.add_get('/', self.index_handler)
        self.app.router.add_get('/ws', self.websocket_handler)
        self.app.router.add_post('/api/process', self.process_handler)
        self.app.router.add_get('/api/tasks', self.get_tasks_handler)
        self.app.router.add_get('/api/task/{task_id}/status', self.get_task_status_handler)
        self.app.router.add_post('/api/task/{task_id}/cancel', self.cancel_task_handler)
        self.app.router.add_get('/api/system/info', self.get_system_info_handler)
        self.app.router.add_get('/api/system/metrics', self.get_system_metrics_handler)
        self.app.router.add_static('/static', Path(__file__).parent / 'static')
    
    def setup_cors(self):
        """设置CORS"""
        cors = aiohttp_cors.setup(self.app, defaults={
            "*": aiohttp_cors.ResourceOptions(
                allow_credentials=True,
                expose_headers="*",
                allow_headers="*",
            )
        })
        
        for route in list(self.app.router.routes()):
            cors.add(route)
    
    async def index_handler(self, request):
        """主页处理器"""
        return web.FileResponse(Path(__file__).parent / 'index.html')
    
    async def websocket_handler(self, request):
        """WebSocket处理器"""
        ws = web.WebSocketResponse()
        await ws.prepare(request)
        
        self.websockets.append(ws)
        logger.info(f"WebSocket client connected: {request.remote}")
        
        try:
            async for msg in ws:
                if msg.type == WSMsgType.TEXT:
                    data = json.loads(msg.data)
                    await self.handle_websocket_message(ws, data)
                elif msg.type == WSMsgType.ERROR:
                    logger.error(f"WebSocket error: {ws.exception()}")
        finally:
            self.websockets.remove(ws)
            logger.info(f"WebSocket client disconnected: {request.remote}")
        
        return ws
    
    async def handle_websocket_message(self, ws, data):
        """处理WebSocket消息"""
        msg_type = data.get('type')
        
        if msg_type == 'get_task_status':
            task_id = data.get('taskId')
            if task_id:
                task = self.task_manager.get_task_status(task_id)
                await ws.send_json({
                    'type': 'task_status',
                    'task': task
                })
        
        elif msg_type == 'cancel_task':
            task_id = data.get('taskId')
            if task_id:
                success = self.task_manager.cancel_task(task_id)
                await ws.send_json({
                    'type': 'task_cancelled',
                    'taskId': task_id,
                    'success': success
                })
    
    async def process_handler(self, request):
        """视频处理请求处理器"""
        try:
            reader = await request.multipart()
            
            video_data = None
            options = {}
            
            async for part in reader:
                if part.name == 'video':
                    video_data = await part.read()
                elif part.name == 'options':
                    options_text = await part.text()
                    options = json.loads(options_text)
            
            if not video_data:
                return web.json_response({
                    'success': False,
                    'error': 'No video file provided'
                }, status=400)
            
            # 提交任务
            task_data = {
                'video_data': video_data,
                'processingType': options.get('processingType', 'style_transfer'),
                'aiModel': options.get('aiModel', 'stable_diffusion'),
                'frameRate': options.get('frameRate', 30),
                'quality': options.get('quality', 95),
                'enableAudio': options.get('enableAudio', True)
            }
            
            task_id = self.task_manager.submit_task(task_data)
            
            return web.json_response({
                'success': True,
                'taskId': task_id
            })
            
        except Exception as e:
            logger.error(f"Process handler error: {e}")
            return web.json_response({
                'success': False,
                'error': str(e)
            }, status=500)
    
    async def get_tasks_handler(self, request):
        """获取所有任务处理器"""
        tasks = self.task_manager.get_all_tasks()
        return web.json_response(tasks)
    
    async def get_task_status_handler(self, request):
        """获取任务状态处理器"""
        task_id = request.match_info['task_id']
        task = self.task_manager.get_task_status(task_id)
        
        if task:
            return web.json_response(task)
        else:
            return web.json_response({
                'error': 'Task not found'
            }, status=404)
    
    async def cancel_task_handler(self, request):
        """取消任务处理器"""
        task_id = request.match_info['task_id']
        success = self.task_manager.cancel_task(task_id)
        
        return web.json_response({
            'success': success
        })
    
    async def get_system_info_handler(self, request):
        """获取系统信息处理器"""
        try:
            # 获取FFmpeg版本
            ffmpeg_version = "Unknown"
            try:
                result = subprocess.run(['ffmpeg', '-version'], 
                                      capture_output=True, text=True)
                if result.returncode == 0:
                    ffmpeg_version = result.stdout.split('\n')[0].split(' ')[2]
            except:
                pass
            
            info = {
                'os': f"{platform.system()} {platform.release()}",
                'cpuCores': psutil.cpu_count(logical=False),
                'totalMemory': psutil.virtual_memory().total // (1024 * 1024),
                'availableMemory': psutil.virtual_memory().available // (1024 * 1024),
                'pythonVersion': platform.python_version(),
                'ffmpegVersion': ffmpeg_version
            }
            
            return web.json_response(info)
            
        except Exception as e:
            logger.error(f"Get system info error: {e}")
            return web.json_response({
                'error': str(e)
            }, status=500)
    
    async def get_system_metrics_handler(self, request):
        """获取系统指标处理器"""
        try:
            cpu_percent = psutil.cpu_percent(interval=1)
            memory_info = psutil.virtual_memory()
            
            metrics = {
                'cpuUsage': cpu_percent,
                'memoryUsage': memory_info.used // (1024 * 1024),
                'totalMemory': memory_info.total // (1024 * 1024),
                'fps': 30.0,  # 模拟处理速度
                'activeTasks': len(self.task_manager.active_tasks),
                'queueSize': len(self.task_manager.task_queue)
            }
            
            return web.json_response(metrics)
            
        except Exception as e:
            logger.error(f"Get system metrics error: {e}")
            return web.json_response({
                'error': str(e)
            }, status=500)
    
    async def broadcast_task_update(self, task: Dict[str, Any]):
        """广播任务更新到所有WebSocket客户端"""
        message = {
            'type': 'task_status',
            'task': task
        }
        
        for ws in self.websockets:
            try:
                await ws.send_json(message)
            except Exception as e:
                logger.error(f"Failed to send WebSocket message: {e}")
    
    def run(self, host='0.0.0.0', port=8080):
        """运行服务器"""
        logger.info(f"Starting server on {host}:{port}")
        web.run_app(self.app, host=host, port=port)

def main():
    """主函数"""
    import argparse
    
    parser = argparse.ArgumentParser(description='AI Video Processing Server')
    parser.add_argument('--host', default='0.0.0.0', help='Host to bind to')
    parser.add_argument('--port', type=int, default=8080, help='Port to bind to')
    parser.add_argument('--workers', type=int, default=4, help='Number of worker threads')
    
    args = parser.parse_args()
    
    server = WebServer()
    server.task_manager.workers = args.workers
    server.run(host=args.host, port=args.port)

if __name__ == '__main__':
    main()
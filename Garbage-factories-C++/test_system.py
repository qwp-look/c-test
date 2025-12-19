#!/usr/bin/env python3
"""
AI视频处理系统测试脚本
测试核心功能和性能
"""

import os
import sys
import time
import json
import tempfile
import subprocess
import threading
from pathlib import Path
from datetime import datetime
import requests
import cv2
import numpy as np

class SystemTester:
    """系统测试器"""
    
    def __init__(self, base_url="http://localhost:8080"):
        self.base_url = base_url
        self.test_results = []
        self.start_time = time.time()
    
    def log(self, message, level="INFO"):
        """日志输出"""
        timestamp = datetime.now().strftime("%H:%M:%S")
        print(f"[{timestamp}] [{level}] {message}")
    
    def create_test_video(self, duration=5, fps=30, resolution=(640, 480)):
        """创建测试视频"""
        self.log("创建测试视频...")
        
        # 创建临时文件
        temp_file = tempfile.NamedTemporaryFile(suffix='.mp4', delete=False)
        output_path = temp_file.name
        temp_file.close()
        
        # 使用OpenCV创建测试视频
        fourcc = cv2.VideoWriter_fourcc(*'mp4v')
        writer = cv2.VideoWriter(output_path, fourcc, fps, resolution)
        
        # 创建彩色动画
        total_frames = duration * fps
        for frame_num in range(total_frames):
            # 创建渐变背景
            t = frame_num / total_frames
            r = int(255 * (0.5 + 0.5 * np.sin(t * 2 * np.pi)))
            g = int(255 * (0.5 + 0.5 * np.sin(t * 2 * np.pi + 2 * np.pi / 3)))
            b = int(255 * (0.5 + 0.5 * np.sin(t * 2 * np.pi + 4 * np.pi / 3)))
            
            frame = np.full((*resolution[::-1], 3), (b, g, r), dtype=np.uint8)
            
            # 添加文字
            text = f"Test Frame {frame_num + 1}/{total_frames}"
            cv2.putText(frame, text, (50, 50), cv2.FONT_HERSHEY_SIMPLEX, 
                       1, (255, 255, 255), 2)
            
            writer.write(frame)
        
        writer.release()
        
        self.log(f"测试视频创建完成: {output_path}")
        return output_path
    
    def test_server_connection(self):
        """测试服务器连接"""
        self.log("测试服务器连接...")
        
        try:
            response = requests.get(f"{self.base_url}/api/system/info", timeout=10)
            if response.status_code == 200:
                info = response.json()
                self.log(f"服务器连接成功 ✓")
                self.log(f"  操作系统: {info.get('os', 'Unknown')}")
                self.log(f"  CPU核心: {info.get('cpuCores', 'Unknown')}")
                self.log(f"  总内存: {info.get('totalMemory', 'Unknown')} MB")
                return True
            else:
                self.log(f"服务器连接失败: HTTP {response.status_code}", "ERROR")
                return False
                
        except requests.exceptions.RequestException as e:
            self.log(f"服务器连接失败: {e}", "ERROR")
            return False
    
    def test_video_upload(self, video_path):
        """测试视频上传"""
        self.log("测试视频上传...")
        
        try:
            with open(video_path, 'rb') as f:
                files = {'video': f}
                data = {
                    'options': json.dumps({
                        'processingType': 'sketch',
                        'frameRate': 30,
                        'quality': 80,
                        'enableAudio': False
                    })
                }
                
                response = requests.post(f"{self.base_url}/api/process", 
                                       files=files, data=data, timeout=30)
                
                if response.status_code == 200:
                    result = response.json()
                    if result.get('success'):
                        task_id = result.get('taskId')
                        self.log(f"视频上传成功 ✓")
                        self.log(f"任务ID: {task_id}")
                        return task_id
                    else:
                        self.log(f"视频处理失败: {result.get('error')}", "ERROR")
                        return None
                else:
                    self.log(f"上传失败: HTTP {response.status_code}", "ERROR")
                    return None
                    
        except requests.exceptions.RequestException as e:
            self.log(f"上传失败: {e}", "ERROR")
            return None
    
    def test_task_monitoring(self, task_id):
        """测试任务监控"""
        self.log("测试任务监控...")
        
        max_retries = 60  # 最多等待60秒
        retry_interval = 1
        
        for i in range(max_retries):
            try:
                response = requests.get(f"{self.base_url}/api/task/{task_id}/status", 
                                      timeout=5)
                
                if response.status_code == 200:
                    task_info = response.json()
                    status = task_info.get('status')
                    progress = task_info.get('progress', 0)
                    current_stage = task_info.get('current_stage', 'Unknown')
                    
                    if i % 10 == 0:  # 每10次更新显示一次
                        self.log(f"任务状态: {status} | 进度: {progress}% | 阶段: {current_stage}")
                    
                    if status == 'completed':
                        self.log(f"任务完成 ✓")
                        return True
                    elif status == 'failed':
                        error = task_info.get('error', 'Unknown error')
                        self.log(f"任务失败: {error}", "ERROR")
                        return False
                    elif status == 'cancelled':
                        self.log("任务已取消", "WARNING")
                        return False
                else:
                    self.log(f"获取任务状态失败: HTTP {response.status_code}", "ERROR")
                    return False
                    
            except requests.exceptions.RequestException as e:
                self.log(f"获取任务状态失败: {e}", "ERROR")
                return False
            
            time.sleep(retry_interval)
        
        self.log("任务监控超时", "ERROR")
        return False
    
    def test_system_metrics(self):
        """测试系统指标"""
        self.log("测试系统指标...")
        
        try:
            response = requests.get(f"{self.base_url}/api/system/metrics", timeout=5)
            if response.status_code == 200:
                metrics = response.json()
                
                cpu_usage = metrics.get('cpuUsage', 0)
                memory_usage = metrics.get('memoryUsage', 0)
                active_tasks = metrics.get('activeTasks', 0)
                queue_size = metrics.get('queueSize', 0)
                
                self.log(f"系统指标获取成功 ✓")
                self.log(f"  CPU使用率: {cpu_usage}%")
                self.log(f"  内存使用: {memory_usage} MB")
                self.log(f"  活跃任务: {active_tasks}")
                self.log(f"  队列大小: {queue_size}")
                
                return True
            else:
                self.log(f"获取系统指标失败: HTTP {response.status_code}", "ERROR")
                return False
                
        except requests.exceptions.RequestException as e:
            self.log(f"获取系统指标失败: {e}", "ERROR")
            return False
    
    def test_task_queue(self):
        """测试任务队列"""
        self.log("测试任务队列...")
        
        try:
            response = requests.get(f"{self.base_url}/api/tasks", timeout=5)
            if response.status_code == 200:
                tasks = response.json()
                self.log(f"任务列表获取成功 ✓")
                self.log(f"总任务数: {len(tasks)}")
                
                # 显示任务状态分布
                status_count = {}
                for task in tasks:
                    status = task.get('status', 'unknown')
                    status_count[status] = status_count.get(status, 0) + 1
                
                for status, count in status_count.items():
                    self.log(f"  {status}: {count}")
                
                return True
            else:
                self.log(f"获取任务列表失败: HTTP {response.status_code}", "ERROR")
                return False
                
        except requests.exceptions.RequestException as e:
            self.log(f"获取任务列表失败: {e}", "ERROR")
            return False
    
    def test_concurrent_processing(self):
        """测试并发处理"""
        self.log("测试并发处理...")
        
        # 创建多个测试视频
        video_paths = []
        for i in range(3):
            video_path = self.create_test_video(duration=3, resolution=(320, 240))
            video_paths.append(video_path)
        
        task_ids = []
        
        # 提交多个任务
        for i, video_path in enumerate(video_paths):
            self.log(f"提交并发任务 {i+1}/3...")
            task_id = self.test_video_upload(video_path)
            if task_id:
                task_ids.append(task_id)
        
        if len(task_ids) == 0:
            self.log("没有任务成功提交", "ERROR")
            return False
        
        # 监控所有任务
        self.log(f"监控 {len(task_ids)} 个并发任务...")
        completed_count = 0
        
        for task_id in task_ids:
            if self.test_task_monitoring(task_id):
                completed_count += 1
        
        # 清理测试视频
        for video_path in video_paths:
            try:
                os.unlink(video_path)
            except:
                pass
        
        success_rate = completed_count / len(task_ids) * 100
        self.log(f"并发测试完成: {completed_count}/{len(task_ids)} ({success_rate:.1f}%)")
        
        return success_rate >= 66.7  # 至少2/3的任务成功
    
    def run_full_test(self):
        """运行完整测试"""
        self.log("开始系统完整测试...")
        self.log("=" * 50)
        
        test_results = []
        
        # 1. 服务器连接测试
        test_results.append(("服务器连接", self.test_server_connection()))
        
        # 2. 系统指标测试
        test_results.append(("系统指标", self.test_system_metrics()))
        
        # 3. 任务队列测试
        test_results.append(("任务队列", self.test_task_queue()))
        
        # 4. 创建测试视频
        test_video = self.create_test_video(duration=3, resolution=(320, 240))
        
        try:
            # 5. 视频上传和处理测试
            task_id = self.test_video_upload(test_video)
            if task_id:
                test_results.append(("视频上传", True))
                test_results.append(("任务处理", self.test_task_monitoring(task_id)))
            else:
                test_results.append(("视频上传", False))
                test_results.append(("任务处理", False))
            
            # 6. 并发处理测试
            test_results.append(("并发处理", self.test_concurrent_processing()))
            
        finally:
            # 清理测试视频
            try:
                os.unlink(test_video)
            except:
                pass
        
        # 测试结果汇总
        self.log("=" * 50)
        self.log("测试结果汇总:")
        
        passed = 0
        total = len(test_results)
        
        for test_name, result in test_results:
            status = "✅ 通过" if result else "❌ 失败"
            self.log(f"  {test_name}: {status}")
            if result:
                passed += 1
        
        success_rate = passed / total * 100
        total_time = time.time() - self.start_time
        
        self.log(f"\n测试完成: {passed}/{total} 通过 ({success_rate:.1f}%)")
        self.log(f"总耗时: {total_time:.1f} 秒")
        
        if success_rate >= 80:
            self.log("🎉 系统测试通过！", "SUCCESS")
            return True
        else:
            self.log("⚠️  系统测试未完全通过，请检查失败的项目", "WARNING")
            return False

def main():
    """主函数"""
    import argparse
    
    parser = argparse.ArgumentParser(description="AI视频处理系统测试工具")
    parser.add_argument("--url", default="http://localhost:8080", 
                       help="服务器URL (默认: http://localhost:8080)")
    parser.add_argument("--quick", action="store_true",
                       help="快速测试（只测试基本功能）")
    
    args = parser.parse_args()
    
    tester = SystemTester(args.url)
    
    if args.quick:
        # 快速测试
        tester.log("执行快速测试...")
        success = tester.test_server_connection()
        if success:
            tester.log("🎉 快速测试通过！", "SUCCESS")
        else:
            tester.log("❌ 快速测试失败！", "ERROR")
    else:
        # 完整测试
        success = tester.run_full_test()
        if not success:
            sys.exit(1)

if __name__ == "__main__":
    main()
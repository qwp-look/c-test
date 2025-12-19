#!/usr/bin/env python3
"""
AI视频处理系统部署脚本
支持多种部署方式和环境配置
"""

import os
import sys
import platform
import subprocess
import shutil
import argparse
import json
import time
from pathlib import Path

class DeployManager:
    """部署管理器"""
    
    def __init__(self):
        self.system = platform.system()
        self.architecture = platform.machine()
        self.python_version = platform.python_version()
        self.project_root = Path(__file__).parent
        
    def log(self, message, level="INFO"):
        """日志输出"""
        timestamp = time.strftime("%Y-%m-%d %H:%M:%S")
        print(f"[{timestamp}] [{level}] {message}")
    
    def check_system_requirements(self):
        """检查系统要求"""
        self.log("检查系统要求...")
        
        # 检查Python版本
        if sys.version_info < (3, 10):
            self.log("需要Python 3.10或更高版本", "ERROR")
            return False
        
        self.log(f"Python版本: {self.python_version} ✓")
        self.log(f"操作系统: {self.system} {platform.release()}")
        self.log(f"架构: {self.architecture}")
        
        return True
    
    def install_dependencies(self):
        """安装依赖"""
        self.log("安装Python依赖...")
        
        try:
            # 升级pip
            subprocess.run([sys.executable, "-m", "pip", "install", "--upgrade", "pip"], 
                         check=True, capture_output=True)
            
            # 安装主要依赖
            subprocess.run([sys.executable, "-m", "pip", "install", "-r", "requirements.txt"], 
                         check=True, capture_output=True)
            
            self.log("依赖安装完成 ✓")
            return True
            
        except subprocess.CalledProcessError as e:
            self.log(f"依赖安装失败: {e}", "ERROR")
            return False
    
    def check_external_tools(self):
        """检查外部工具"""
        self.log("检查外部工具...")
        
        # 检查FFmpeg
        ffmpeg_path = shutil.which('ffmpeg')
        if not ffmpeg_path:
            self.log("FFmpeg未找到，请手动安装", "WARNING")
            return False
        
        try:
            result = subprocess.run(['ffmpeg', '-version'], 
                                  capture_output=True, text=True)
            if result.returncode == 0:
                version = result.stdout.split('\n')[0]
                self.log(f"FFmpeg版本: {version} ✓")
            else:
                self.log("FFmpeg版本检查失败", "ERROR")
                return False
        except Exception as e:
            self.log(f"FFmpeg检查失败: {e}", "ERROR")
            return False
        
        return True
    
    def setup_directories(self):
        """设置项目目录"""
        self.log("设置项目目录...")
        
        directories = [
            'uploads',
            'outputs', 
            'logs',
            'models',
            'temp',
            'static'
        ]
        
        for dir_name in directories:
            dir_path = self.project_root / dir_name
            dir_path.mkdir(exist_ok=True)
            self.log(f"创建目录: {dir_name}")
        
        return True
    
    def build_cpp_components(self):
        """编译C++组件"""
        self.log("编译C++组件...")
        
        # 检查CMake
        if not shutil.which('cmake'):
            self.log("CMake未找到，跳过C++组件编译", "WARNING")
            return True
        
        try:
            # 创建构建目录
            build_dir = self.project_root / 'build'
            build_dir.mkdir(exist_ok=True)
            
            # 运行CMake
            os.chdir(build_dir)
            subprocess.run(['cmake', '..'], check=True, capture_output=True)
            
            # 编译
            if self.system == "Windows":
                subprocess.run(['cmake', '--build', '.', '--config', 'Release'], 
                             check=True, capture_output=True)
            else:
                subprocess.run(['make', '-j4'], check=True, capture_output=True)
            
            self.log("C++组件编译完成 ✓")
            os.chdir(self.project_root)
            return True
            
        except subprocess.CalledProcessError as e:
            self.log(f"C++组件编译失败: {e}", "ERROR")
            os.chdir(self.project_root)
            return False
    
    def create_start_scripts(self):
        """创建启动脚本"""
        self.log("创建启动脚本...")
        
        if self.system == "Windows":
            # Windows启动脚本
            script_content = """@echo off
echo 🚀 AI视频处理系统启动中...
python -m pip install -r requirements.txt
python check_environment.py
if errorlevel 1 (
    echo ❌ 环境检查失败
    pause
    exit /b 1
)
python server.py --port 8080 --workers 4
echo 服务器已启动，访问: http://localhost:8080
pause
"""
            with open("start_server.bat", "w", encoding="utf-8") as f:
                f.write(script_content)
            
        else:
            # Linux/macOS启动脚本
            script_content = """#!/bin/bash
echo "🚀 AI视频处理系统启动中..."
python3 -m pip install -r requirements.txt
python3 check_environment.py
if [ $? -ne 0 ]; then
    echo "❌ 环境检查失败"
    exit 1
fi
python3 server.py --port 8080 --workers 4
"""
            with open("start_server.sh", "w", encoding="utf-8") as f:
                f.write(script_content)
            os.chmod("start_server.sh", 0o755)
        
        return True
    
    def create_config_file(self):
        """创建配置文件"""
        self.log("创建配置文件...")
        
        config = {
            "server": {
                "host": "0.0.0.0",
                "port": 8080,
                "debug": False,
                "max_workers": 4,
                "max_queue_size": 20
            },
            "processing": {
                "default_fps": 30,
                "default_quality": 95,
                "max_video_size": "500MB",
                "supported_formats": ["mp4", "avi", "mov", "mkv"]
            },
            "ai_models": {
                "model_path": "./models",
                "device": "auto",  # auto, cpu, cuda
                "enable_gpu": True
            },
            "limits": {
                "max_concurrent_tasks": 4,
                "max_memory_usage": 80,
                "max_cpu_usage": 90
            }
        }
        
        with open("config.json", "w", encoding="utf-8") as f:
            json.dump(config, f, indent=2, ensure_ascii=False)
        
        return True
    
    def create_dockerfile(self):
        """创建Dockerfile"""
        self.log("创建Docker配置文件...")
        
        dockerfile_content = """FROM python:3.10-slim

# 安装系统依赖
RUN apt-get update && apt-get install -y \\
    ffmpeg \\
    cmake \\
    build-essential \\
    libgl1-mesa-glx \\
    libglib2.0-0 \\
    libsm6 \\
    libxext6 \\
    libxrender-dev \\
    libgomp1 \\
    && rm -rf /var/lib/apt/lists/*

# 设置工作目录
WORKDIR /app

# 复制项目文件
COPY requirements.txt .
COPY . .

# 安装Python依赖
RUN pip install --no-cache-dir -r requirements.txt

# 创建必要目录
RUN mkdir -p uploads outputs logs models temp

# 暴露端口
EXPOSE 8080

# 启动命令
CMD ["python", "server.py", "--port", "8080", "--workers", "4"]
"""
        
        with open("Dockerfile", "w", encoding="utf-8") as f:
            f.write(dockerfile_content)
        
        # 创建docker-compose.yml
        compose_content = """version: '3.8'

services:
  video-processor:
    build: .
    ports:
      - "8080:8080"
    volumes:
      - ./uploads:/app/uploads
      - ./outputs:/app/outputs
      - ./models:/app/models
      - ./logs:/app/logs
    environment:
      - PYTHONPATH=/app
      - CUDA_VISIBLE_DEVICES=0
    deploy:
      resources:
        reservations:
          devices:
            - driver: nvidia
              count: 1
              capabilities: [gpu]
"""
        
        with open("docker-compose.yml", "w", encoding="utf-8") as f:
            f.write(compose_content)
        
        return True
    
    def create_systemd_service(self):
        """创建systemd服务文件"""
        if self.system != "Linux":
            return True
        
        self.log("创建systemd服务文件...")
        
        service_content = """[Unit]
Description=AI Video Processing System
After=network.target

[Service]
Type=simple
User=%i
WorkingDirectory={project_root}
ExecStart={python_path} server.py --port 8080 --workers 4
Restart=always
RestartSec=10
Environment=PYTHONPATH={project_root}

[Install]
WantedBy=multi-user.target
""".format(
            project_root=self.project_root,
            python_path=sys.executable
        )
        
        with open("video-processor.service", "w", encoding="utf-8") as f:
            f.write(service_content)
        
        self.log("systemd服务文件已创建: video-processor.service")
        self.log("安装命令: sudo cp video-processor.service /etc/systemd/system/")
        self.log("启动命令: sudo systemctl start video-processor")
        
        return True
    
    def create_documentation(self):
        """创建部署文档"""
        self.log("创建部署文档...")
        
        deploy_doc = """# 部署指南

## 快速部署

### 方法1: 直接部署
```bash
# 运行部署脚本
python deploy.py --full

# 启动服务
./start_server.sh    # Linux/macOS
# 或
start_server.bat     # Windows
```

### 方法2: Docker部署
```bash
# 构建镜像
docker build -t ai-video-processor .

# 运行容器
docker run -p 8080:8080 -v $(pwd)/uploads:/app/uploads -v $(pwd)/outputs:/app/uploads ai-video-processor
```

### 方法3: Docker Compose部署
```bash
docker-compose up -d
```

### 方法4: 系统服务部署 (Linux)
```bash
# 安装服务
sudo cp video-processor.service /etc/systemd/system/
sudo systemctl daemon-reload

# 启动服务
sudo systemctl start video-processor
sudo systemctl enable video-processor
```

## 配置说明

编辑 `config.json` 文件来配置系统参数：

```json
{
  "server": {
    "host": "0.0.0.0",
    "port": 8080,
    "max_workers": 4
  },
  "processing": {
    "default_fps": 30,
    "default_quality": 95
  },
  "ai_models": {
    "device": "auto",
    "enable_gpu": true
  }
}
```

## 访问系统

部署完成后，通过浏览器访问：
http://localhost:8080

## 故障排除

### 端口被占用
修改 `config.json` 中的端口号，或停止占用该端口的服务。

### 内存不足
减少 `max_workers` 数量，或增加系统交换空间。

### GPU不可用
设置 `"enable_gpu": false` 使用CPU模式。

## 监控和维护

### 查看日志
```bash
# 查看系统日志
sudo journalctl -u video-processor -f

# 查看应用日志
tail -f logs/app.log
```

### 备份数据
```bash
# 备份上传的视频
tar -czf uploads_backup.tar.gz uploads/

# 备份处理结果
tar -czf outputs_backup.tar.gz outputs/
```

### 更新系统
```bash
# 拉取最新代码
git pull origin main

# 重新部署
python deploy.py --update
```
"""
        
        with open("DEPLOYMENT_GUIDE.md", "w", encoding="utf-8") as f:
            f.write(deploy_doc)
        
        return True
    
    def deploy(self, full_deployment=True):
        """执行部署"""
        self.log("开始部署AI视频处理系统...")
        
        steps = [
            ("系统要求检查", self.check_system_requirements),
            ("安装依赖", self.install_dependencies),
            ("检查外部工具", self.check_external_tools),
            ("设置目录", self.setup_directories),
            ("编译C++组件", self.build_cpp_components),
            ("创建启动脚本", self.create_start_scripts),
            ("创建配置文件", self.create_config_file),
            ("创建Docker配置", self.create_dockerfile),
            ("创建系统服务", self.create_systemd_service),
            ("创建文档", self.create_documentation)
        ]
        
        if not full_deployment:
            # 只执行核心步骤
            steps = steps[:6]
        
        success_count = 0
        total_count = len(steps)
        
        for step_name, step_func in steps:
            try:
                self.log(f"执行: {step_name}...")
                if step_func():
                    self.log(f"✅ {step_name} 完成")
                    success_count += 1
                else:
                    self.log(f"❌ {step_name} 失败", "ERROR")
            except Exception as e:
                self.log(f"❌ {step_name} 出错: {e}", "ERROR")
        
        # 总结
        self.log("=" * 50)
        self.log(f"部署完成: {success_count}/{total_count} 步骤成功")
        
        if success_count == total_count:
            self.log("🎉 部署成功！系统已准备就绪。", "SUCCESS")
            self.log("下一步: 运行启动脚本来启动服务")
        else:
            self.log("⚠️  部署部分完成，请检查失败的项目", "WARNING")
        
        return success_count == total_count
    
    def cleanup(self):
        """清理部署文件"""
        self.log("清理部署文件...")
        
        files_to_clean = [
            "start_server.sh",
            "start_server.bat",
            "video-processor.service",
            "DEPLOYMENT_GUIDE.md"
        ]
        
        for file_path in files_to_clean:
            if os.path.exists(file_path):
                os.remove(file_path)
                self.log(f"删除文件: {file_path}")
        
        return True

def main():
    """主函数"""
    parser = argparse.ArgumentParser(description="AI视频处理系统部署工具")
    parser.add_argument("--full", action="store_true", 
                       help="执行完整部署（包括Docker和系统服务）")
    parser.add_argument("--basic", action="store_true",
                       help="执行基本部署（仅核心功能）")
    parser.add_argument("--cleanup", action="store_true",
                       help="清理部署文件")
    parser.add_argument("--check", action="store_true",
                       help="仅检查环境")
    
    args = parser.parse_args()
    
    deploy_manager = DeployManager()
    
    if args.check:
        # 仅检查环境
        deploy_manager.check_system_requirements()
        deploy_manager.check_external_tools()
        deploy_manager.check_system_resources()
        return
    
    elif args.cleanup:
        # 清理部署文件
        deploy_manager.cleanup()
        return
    
    else:
        # 执行部署
        full_deployment = args.full or not args.basic
        success = deploy_manager.deploy(full_deployment)
        
        if not success:
            sys.exit(1)

if __name__ == "__main__":
    main()
# AI视频二次创作系统 - 构建和部署指南

## 🚀 快速开始

### 方法1: 一键部署 (推荐)

```bash
# 1. 运行部署脚本
python deploy.py --full

# 2. 启动系统
./start_server.sh          # Linux/macOS
# 或
start_server.bat           # Windows

# 3. 访问系统
# 打开浏览器访问: http://localhost:8080
```

### 方法2: 手动部署

#### 环境准备
```bash
# 1. 检查环境
python check_environment.py

# 2. 安装依赖
pip install -r requirements.txt

# 3. 编译C++组件 (可选)
mkdir build && cd build
cmake ..
make -j$(nproc)           # Linux/macOS
# 或
cmake --build . --config Release  # Windows
```

#### 启动服务
```bash
# 启动Python后端
python server.py --port 8080 --workers 4

# 启动C++处理引擎 (可选)
./build/VideoProcessor --server --port 8081 --workers 4
```

## 📦 部署选项

### 选项1: 直接部署
适用于: 开发环境、小规模生产环境

```bash
# 安装系统依赖
# Ubuntu/Debian:
sudo apt update
sudo apt install ffmpeg cmake build-essential

# macOS:
brew install ffmpeg cmake

# Windows:
# 下载并安装 FFmpeg 和 CMake
```

### 选项2: Docker部署
适用于: 生产环境、容器化部署

```bash
# 构建镜像
docker build -t ai-video-processor .

# 运行容器
docker run -d \
  -p 8080:8080 \
  -v $(pwd)/uploads:/app/uploads \
  -v $(pwd)/outputs:/app/outputs \
  -v $(pwd)/models:/app/models \
  ai-video-processor
```

### 选项3: Docker Compose部署
适用于: 复杂环境、多服务部署

```bash
# 启动服务
docker-compose up -d

# 查看日志
docker-compose logs -f
```

### 选项4: 系统服务部署 (Linux)
适用于: 生产服务器、长期运行

```bash
# 安装服务
sudo cp video-processor.service /etc/systemd/system/
sudo systemctl daemon-reload

# 启动服务
sudo systemctl start video-processor
sudo systemctl enable video-processor

# 查看状态
sudo systemctl status video-processor
```

## 🔧 配置说明

### 配置文件
编辑 `config.json` 文件来自定义系统配置：

```json
{
  "server": {
    "host": "0.0.0.0",
    "port": 8080,
    "debug": false,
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
    "device": "auto",
    "enable_gpu": true
  },
  "limits": {
    "max_concurrent_tasks": 4,
    "max_memory_usage": 80,
    "max_cpu_usage": 90
  }
}
```

### 环境变量
也可以通过环境变量进行配置：

```bash
export VIDEO_PROCESSOR_HOST=0.0.0.0
export VIDEO_PROCESSOR_PORT=8080
export VIDEO_PROCESSOR_MAX_WORKERS=4
export VIDEO_PROCESSOR_DEVICE=cuda  # 或 cpu
export VIDEO_PROCESSOR_MODEL_PATH=./models
```

## 📊 系统监控

### 健康检查
```bash
# 检查系统状态
curl http://localhost:8080/api/system/info

# 检查系统指标
curl http://localhost:8080/api/system/metrics

# 查看任务队列
curl http://localhost:8080/api/tasks
```

### 日志查看
```bash
# 查看应用日志
tail -f logs/app.log

# 查看系统日志 (systemd)
sudo journalctl -u video-processor -f

# 查看Docker日志
docker logs -f video-processor
```

## 🧪 测试系统

### 运行测试
```bash
# 快速测试
python test_system.py --quick

# 完整测试
python test_system.py

# 指定服务器测试
python test_system.py --url http://your-server:8080
```

### 性能测试
```bash
# 使用locust进行负载测试
pip install locust
locust -f tests/performance_test.py --host=http://localhost:8080
```

## 🔒 安全配置

### 基本安全
```bash
# 设置防火墙
sudo ufw allow 8080/tcp
sudo ufw enable

# 使用反向代理 (Nginx)
sudo apt install nginx
sudo cp deployment/nginx.conf /etc/nginx/sites-available/video-processor
sudo ln -s /etc/nginx/sites-available/video-processor /etc/nginx/sites-enabled/
sudo nginx -t
sudo systemctl restart nginx
```

### SSL证书
```bash
# 使用Let's Encrypt
sudo apt install certbot python3-certbot-nginx
sudo certbot --nginx -d your-domain.com
```

## 📈 性能优化

### 系统优化
```bash
# 增加文件描述符限制
echo "fs.file-max = 65535" | sudo tee -a /etc/sysctl.conf
sudo sysctl -p

# 优化网络设置
echo "net.core.somaxconn = 65535" | sudo tee -a /etc/sysctl.conf
echo "net.ipv4.tcp_max_syn_backlog = 65535" | sudo tee -a /etc/sysctl.conf
```

### 应用优化
```python
# 调整工作线程数
# 通常为CPU核心数的1-2倍
workers = min(32, os.cpu_count() + 4)

# 调整队列大小
# 根据内存和处理时间调整
max_queue_size = 100

# 启用GPU加速
# 如果有NVIDIA GPU
enable_gpu = True
device = "cuda"
```

## 🐛 故障排除

### 常见问题

#### 1. 端口被占用
```bash
# 查找占用端口的进程
sudo lsof -i :8080
# 或
sudo netstat -tulpn | grep 8080

# 修改配置文件使用其他端口
```

#### 2. 内存不足
```bash
# 增加交换空间
sudo fallocate -l 4G /swapfile
sudo chmod 600 /swapfile
sudo mkswap /swapfile
sudo swapon /swapfile

# 或减少工作线程数
export VIDEO_PROCESSOR_MAX_WORKERS=2
```

#### 3. FFmpeg错误
```bash
# 检查FFmpeg安装
ffmpeg -version

# 重新安装FFmpeg
sudo apt remove ffmpeg
sudo apt install ffmpeg
```

#### 4. 权限问题
```bash
# 设置正确的文件权限
sudo chown -R $USER:$USER uploads outputs logs
sudo chmod -R 755 uploads outputs logs
```

### 调试模式
```bash
# 启动调试模式
python server.py --port 8080 --workers 2 --debug

# 查看详细日志
export LOG_LEVEL=DEBUG
python server.py
```

## 📚 维护指南

### 日常维护
```bash
# 清理临时文件
find temp/ -type f -mtime +7 -delete

# 清理旧日志
find logs/ -name "*.log" -mtime +30 -delete

# 备份重要数据
rsync -av uploads/ backups/uploads-$(date +%Y%m%d)/
rsync -av outputs/ backups/outputs-$(date +%Y%m%d)/
```

### 更新系统
```bash
# 拉取最新代码
git pull origin main

# 重新部署
python deploy.py --update

# 重启服务
sudo systemctl restart video-processor
```

## 📞 技术支持

### 获取帮助
- 查看日志文件: `logs/app.log`
- 检查系统状态: `http://localhost:8080/api/system/info`
- 运行诊断脚本: `python check_environment.py`

### 报告问题
- GitHub Issues: https://github.com/qwp-look/Garbage-factories/issues
- 包含以下信息:
  - 系统环境 (OS, Python版本)
  - 错误日志
  - 复现步骤
  - 配置文件

## 🎉 部署完成

部署完成后，您可以通过以下方式访问系统：

- **Web界面**: http://localhost:8080
- **API文档**: http://localhost:8080/api/docs (待添加)
- **监控面板**: http://localhost:8080/monitor (待添加)

开始享受您的AI视频二次创作系统吧！🎬✨
# AI 视频二次创作系统

一个基于C++和Python的高级视频处理系统，支持多线程处理和Web界面控制。

## 🚀 功能特性

### 核心功能
- **视频拆帧**: 将视频分解为连续的图片序列
- **AI处理**: 支持多种AI模型进行风格转换和效果处理
  - Stable Diffusion 风格转换
  - Anime2Sketch 素描效果
  - ComfyUI 动漫风格
- **视频合成**: 将处理后的图片重新合成为视频
- **多线程处理**: 支持并发处理多个任务
- **实时监控**: 实时查看处理进度和系统状态

### 系统特性
- **C++核心**: 高性能的多线程处理引擎
- **Web界面**: 现代化的响应式Web控制界面
- **WebSocket通信**: 实时状态更新和通知
- **RESTful API**: 完整的HTTP API支持
- **系统监控**: CPU、内存使用情况和处理速度监控

## 📦 系统架构

```
┌─────────────────┐    ┌─────────────────┐    ┌─────────────────┐
│   Web Frontend  │    │   C++ Backend   │    │  AI Processing  │
│   (HTML/CSS/JS) │◄──►│  (Multi-thread) │◄──►│  (Python/ML)   │
└─────────────────┘    └─────────────────┘    └─────────────────┘
         │                        │                        │
         └────────────────────────┴────────────────────────┘
                              │
                    ┌─────────────────┐
                    │   WebSocket     │
                    │   Communication │
                    └─────────────────┘
```

### 技术栈
- **前端**: HTML5, CSS3, JavaScript (ES6+), WebSocket
- **后端**: Python 3.10+, aiohttp, asyncio
- **C++核心**: C++17, 多线程, 异步处理
- **AI框架**: PyTorch, Transformers, Diffusers
- **视频处理**: FFmpeg, OpenCV
- **系统监控**: psutil

## 🔧 安装与配置

### 环境要求
- **操作系统**: Windows 10/11, Linux (Ubuntu 20.04+), macOS
- **Python**: 3.10 或更高版本
- **C++编译器**: GCC 9+, Clang 10+, or MSVC 2019+
- **FFmpeg**: 4.0 或更高版本
- **内存**: 最少 8GB RAM (推荐 16GB+)
- **显卡**: NVIDIA GPU with CUDA (可选，用于加速AI处理)

### 安装步骤

1. **克隆项目**
   ```bash
   git clone https://github.com/qwp-look/Garbage-factories.git
   cd Garbage-factories
   ```

2. **安装Python依赖**
   ```bash
   pip install -r requirements.txt
   ```

3. **编译C++组件**
   ```bash
   mkdir build
   cd build
   cmake ..
   make -j$(nproc)  # Linux/macOS
   # 或
   cmake --build . --config Release  # Windows
   ```

4. **安装FFmpeg**
   
   **Ubuntu/Debian:**
   ```bash
   sudo apt update
   sudo apt install ffmpeg
   ```
   
   **macOS:**
   ```bash
   brew install ffmpeg
   ```
   
   **Windows:**
   下载FFmpeg从 https://ffmpeg.org/download.html 并添加到系统PATH

5. **配置AI模型** (可选)
   ```bash
   # 下载预训练模型
   python scripts/download_models.py
   ```

### 配置文件

创建 `.env` 文件进行自定义配置：

```env
# Server Configuration
HOST=0.0.0.0
PORT=8080
DEBUG=false
MAX_WORKERS=4
MAX_QUEUE_SIZE=20

# AI Model Configuration
MODEL_PATH=./models
DEVICE=cuda  # 或 cpu
ENABLE_GPU=true

# Video Processing
DEFAULT_FPS=30
DEFAULT_QUALITY=95
MAX_VIDEO_SIZE=500MB
SUPPORTED_FORMATS=mp4,avi,mov,mkv

# System Limits
MAX_CONCURRENT_TASKS=4
MAX_MEMORY_USAGE=80%
MAX_CPU_USAGE=90%
```

## 🎬 使用方法

### 启动系统

1. **启动后端服务器**
   ```bash
   python server.py --port 8080 --workers 4
   ```

2. **启动C++处理引擎** (可选)
   ```bash
   ./build/VideoProcessor --server --port 8081 --workers 4
   ```

3. **访问Web界面**
   打开浏览器访问: http://localhost:8080

### Web界面操作

1. **上传视频**
   - 拖拽视频文件到上传区域
   - 或点击选择文件按钮
   - 支持格式: MP4, AVI, MOV, MKV

2. **配置处理选项**
   - **处理方式**: 风格转换、素描效果、动漫风格
   - **AI模型**: Stable Diffusion, Anime2Sketch, ComfyUI
   - **帧率**: 1-60 FPS
   - **输出质量**: 1-100%
   - **工作线程数**: 1-16

3. **开始处理**
   - 点击"开始处理"按钮
   - 实时查看处理进度
   - 支持暂停和取消操作

4. **下载结果**
   - 处理完成后自动提供下载链接
   - 支持预览处理后的视频

### API使用

#### 提交处理任务
```bash
curl -X POST http://localhost:8080/api/process \
  -F "video=@input.mp4" \
  -F 'options={"processingType":"sketch","frameRate":30}'
```

#### 获取任务状态
```bash
curl http://localhost:8080/api/task/{task_id}/status
```

#### 获取系统信息
```bash
curl http://localhost:8080/api/system/info
```

## 📊 系统监控

### 实时监控指标
- **CPU使用率**: 实时CPU负载监控
- **内存使用**: 系统内存使用情况
- **处理速度**: 当前处理帧率(FPS)
- **运行时间**: 系统累计运行时间
- **任务统计**: 活跃任务数和队列大小

### 性能优化建议
1. **合理设置工作线程数**: 通常设置为CPU核心数的1-2倍
2. **监控内存使用**: 避免内存溢出，及时处理大视频文件
3. **使用GPU加速**: 对于AI处理，启用GPU可大幅提升性能
4. **调整队列大小**: 根据系统资源调整最大队列长度

## 🔧 开发指南

### 项目结构
```
Garbage-factories/
├── cpp_video_processor.h      # C++核心头文件
├── cpp_video_processor.cpp    # C++核心实现
├── main.cpp                   # C++主程序
├── server.py                  # Python后端服务器
├── index.html                 # Web界面
├── style.css                  # 样式文件
├── script.js                  # 前端脚本
├── CMakeLists.txt             # CMake构建配置
├── requirements.txt           # Python依赖
└── README.md                  # 项目文档
```

### 添加新的AI模型

1. **实现AI处理函数**
   ```python
   # 在 server.py 中添加新的处理函数
   def process_with_new_model(input_path, output_path, options):
       # 实现AI处理逻辑
       pass
   ```

2. **注册处理类型**
   ```python
   # 在 TaskManager 类中添加新的处理类型
   PROCESSING_METHODS = {
       'style_transfer': self._style_transfer,
       'sketch': self._sketch_effect,
       'new_method': self._new_method  # 添加新方法
   }
   ```

3. **更新Web界面**
   ```javascript
   // 在 script.js 中添加新的处理选项
   const processingTypes = {
       'style_transfer': '风格转换',
       'sketch': '素描效果',
       'new_method': '新方法'  // 添加新选项
   };
   ```

### 扩展API

添加新的API端点：

```python
# 在 WebServer 类中添加新的路由
self.app.router.add_get('/api/new_endpoint', self.new_endpoint_handler)

async def new_endpoint_handler(self, request):
    # 实现新的API逻辑
    return web.json_response({'message': 'New API endpoint'})
```

## 🐛 故障排除

### 常见问题

1. **FFmpeg未找到**
   ```bash
   # 检查FFmpeg安装
   ffmpeg -version
   
   # 添加到系统PATH
   export PATH=$PATH:/path/to/ffmpeg
   ```

2. **CUDA/GPU问题**
   ```bash
   # 检查CUDA可用性
   python -c "import torch; print(torch.cuda.is_available())"
   
   # 如果没有GPU，设置CPU模式
   export DEVICE=cpu
   ```

3. **内存不足**
   - 减少工作线程数
   - 降低视频分辨率
   - 增加系统交换空间

4. **WebSocket连接失败**
   - 检查防火墙设置
   - 确认服务器端口开放
   - 检查代理配置

### 日志调试

查看详细日志：
```bash
# 设置调试模式
export DEBUG=true

# 运行服务器并查看日志
python server.py --port 8080 2>&1 | tee server.log
```

## 🤝 贡献指南

欢迎提交Issue和Pull Request来改进项目！

### 开发流程
1. Fork 项目
2. 创建功能分支 (`git checkout -b feature/AmazingFeature`)
3. 提交更改 (`git commit -m 'Add some AmazingFeature'`)
4. 推送到分支 (`git push origin feature/AmazingFeature`)
5. 开启 Pull Request

### 代码规范
- 使用 Black 格式化 Python 代码
- C++ 代码遵循 Google C++ Style Guide
- JavaScript 使用 ESLint 进行代码检查
- 添加适当的注释和文档

## 📄 许可证

本项目采用 MIT 许可证 - 查看 [LICENSE](LICENSE) 文件了解详情。

## 🙏 致谢

- [FFmpeg](https://ffmpeg.org/) - 视频处理核心库
- [OpenCV](https://opencv.org/) - 计算机视觉库
- [PyTorch](https://pytorch.org/) - 深度学习框架
- [Stable Diffusion](https://github.com/CompVis/stable-diffusion) - AI图像生成
- [Anime2Sketch](https://github.com/Mukosame/Anime2Sketch) - 素描效果转换

## 📞 联系方式

- 项目维护者: qwp-look
- 项目地址: https://github.com/qwp-look/Garbage-factories
- 问题反馈: https://github.com/qwp-look/Garbage-factories/issues

---

**注意**: 本项目仅供学习和研究使用，请遵守相关法律法规，尊重知识产权。
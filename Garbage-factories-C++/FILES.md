# 项目文件列表

## 核心文件

### C++组件
- `cpp_video_processor.h` - C++核心头文件，定义数据结构和接口
- `cpp_video_processor.cpp` - C++核心实现，多线程处理和任务管理
- `main.cpp` - C++主程序入口，支持命令行和服务器模式
- `CMakeLists.txt` - CMake构建配置文件

### Python后端
- `server.py` - Python异步Web服务器，提供HTTP API和WebSocket支持
- `requirements.txt` - Python依赖包列表

### Web前端
- `index.html` - 主页面，提供用户界面
- `style.css` - 样式文件，现代化UI设计
- `script.js` - 前端脚本，处理用户交互和实时通信

## 工具和脚本

### 部署和配置
- `deploy.py` - 自动化部署脚本，支持多种部署方式
- `check_environment.py` - 环境检查脚本，验证系统要求
- `start.sh` - Linux/macOS启动脚本
- `start.bat` - Windows启动脚本
- `config.json` - 系统配置文件（由部署脚本生成）

### 测试和验证
- `test_system.py` - 系统测试脚本，验证功能完整性
- `BUILD_AND_DEPLOY.md` - 详细的构建和部署指南

### Docker支持
- `Dockerfile` - Docker镜像构建文件
- `docker-compose.yml` - Docker Compose配置文件

## 文档文件

### 项目文档
- `README.md` - 项目介绍和使用指南
- `PROJECT_SUMMARY.md` - 项目总结和技术文档
- `DEPLOYMENT_GUIDE.md` - 部署指南（由部署脚本生成）
- `LICENSE` - MIT许可证文件
- `FILES.md` - 本文件，项目文件列表

## 目录结构

```
Garbage-factories/
├── 📁 核心代码/
│   ├── cpp_video_processor.h
│   ├── cpp_video_processor.cpp
│   ├── main.cpp
│   ├── server.py
│   ├── index.html
│   ├── style.css
│   └── script.js
│
├── 📁 构建配置/
│   ├── CMakeLists.txt
│   ├── requirements.txt
│   ├── Dockerfile
│   └── docker-compose.yml
│
├── 📁 部署脚本/
│   ├── deploy.py
│   ├── check_environment.py
│   ├── start.sh
│   └── start.bat
│
├── 📁 测试工具/
│   ├── test_system.py
│   └── BUILD_AND_DEPLOY.md
│
├── 📁 文档/
│   ├── README.md
│   ├── PROJECT_SUMMARY.md
│   ├── LICENSE
│   └── FILES.md
│
└── 📁 运行时目录/
    ├── uploads/      # 上传文件目录
    ├── outputs/      # 输出文件目录
    ├── models/       # AI模型目录
    ├── logs/         # 日志文件目录
    ├── temp/         # 临时文件目录
    └── build/        # C++构建目录
```

## 文件分类

### 按功能分类

#### 核心处理
- `cpp_video_processor.h/cpp` - 多线程视频处理核心
- `main.cpp` - C++程序入口
- `server.py` - Python后端服务器

#### 用户界面
- `index.html` - Web界面主页面
- `style.css` - UI样式和布局
- `script.js` - 前端交互逻辑

#### 系统工具
- `deploy.py` - 部署管理工具
- `check_environment.py` - 环境检查工具
- `test_system.py` - 系统测试工具

#### 构建配置
- `CMakeLists.txt` - C++构建配置
- `requirements.txt` - Python依赖配置
- `Dockerfile` - 容器化配置

#### 文档
- `README.md` - 项目说明文档
- `PROJECT_SUMMARY.md` - 技术总结文档
- `BUILD_AND_DEPLOY.md` - 部署指南
- `LICENSE` - 许可证文件

### 按技术栈分类

#### C++技术栈
- `cpp_video_processor.h`
- `cpp_video_processor.cpp`
- `main.cpp`
- `CMakeLists.txt`

#### Python技术栈
- `server.py`
- `requirements.txt`
- `deploy.py`
- `check_environment.py`
- `test_system.py`

#### Web技术栈
- `index.html`
- `style.css`
- `script.js`

#### DevOps技术栈
- `Dockerfile`
- `docker-compose.yml`
- `start.sh`
- `start.bat`

## 文件大小统计

| 文件类型 | 文件数量 | 估计大小 |
|----------|----------|----------|
| C++源文件 | 3 | ~50 KB |
| Python脚本 | 4 | ~30 KB |
| Web文件 | 3 | ~40 KB |
| 配置文件 | 4 | ~10 KB |
| 文档文件 | 6 | ~50 KB |
| 脚本文件 | 4 | ~20 KB |
| **总计** | **24** | **~200 KB** |

## 文件编码

所有文本文件均使用 **UTF-8** 编码，确保跨平台兼容性。

## 许可证

本项目采用 **MIT License**，详见 `LICENSE` 文件。

---

*最后更新: 2024年11月30日*
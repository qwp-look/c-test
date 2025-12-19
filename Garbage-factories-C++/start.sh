#!/bin/bash

# AI视频处理系统启动脚本

set -e

echo "🚀 AI视频处理系统启动脚本"
echo "=========================="

# 检查Python环境
echo "🔍 检查Python环境..."
if ! command -v python3 &> /dev/null; then
    echo "❌ Python3 未找到，请先安装Python 3.10或更高版本"
    exit 1
fi

# 检查虚拟环境
if [ ! -d "venv" ]; then
    echo "📦 创建虚拟环境..."
    python3 -m venv venv
fi

# 激活虚拟环境
echo "🔄 激活虚拟环境..."
source venv/bin/activate

# 安装依赖
echo "📚 安装Python依赖..."
pip install --upgrade pip
pip install -r requirements.txt

# 检查环境
echo "🔍 检查环境..."
python check_environment.py

# 创建必要的目录
echo "📁 创建目录结构..."
mkdir -p uploads
mkdir -p outputs
mkdir -p logs
mkdir -p models

# 设置环境变量
export PYTHONPATH="${PYTHONPATH}:$(pwd)"
export FLASK_ENV=production

# 启动服务器
echo "🚀 启动服务器..."
echo "Web界面将运行在: http://localhost:8080"
echo "按 Ctrl+C 停止服务器"

python server.py --port 8080 --workers 4
@echo off
REM AI视频处理系统启动脚本 (Windows)

echo 🚀 AI视频处理系统启动脚本
echo ==========================

REM 检查Python环境
echo 🔍 检查Python环境...
where python >nul 2>nul
if %errorlevel% neq 0 (
    echo ❌ Python 未找到，请先安装Python 3.10或更高版本
    exit /b 1
)

REM 检查虚拟环境
if not exist "venv" (
    echo 📦 创建虚拟环境...
    python -m venv venv
)

REM 激活虚拟环境
echo 🔄 激活虚拟环境...
call venv\Scripts\activate

REM 安装依赖
echo 📚 安装Python依赖...
python -m pip install --upgrade pip
pip install -r requirements.txt

REM 检查环境
echo 🔍 检查环境...
python check_environment.py

REM 创建必要的目录
echo 📁 创建目录结构...
if not exist "uploads" mkdir uploads
if not exist "outputs" mkdir outputs
if not exist "logs" mkdir logs
if not exist "models" mkdir models

REM 设置环境变量
set PYTHONPATH=%PYTHONPATH%;%CD%
set FLASK_ENV=production

REM 启动服务器
echo 🚀 启动服务器...
echo Web界面将运行在: http://localhost:8080
echo 按 Ctrl+C 停止服务器

python server.py --port 8080 --workers 4

REM 暂停以查看错误信息
pause
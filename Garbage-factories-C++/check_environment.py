#!/usr/bin/env python3
"""
环境检查脚本
检查系统是否满足AI视频处理系统的要求
"""

import sys
import platform
import subprocess
import importlib
import shutil
from pathlib import Path

def check_python_version():
    """检查Python版本"""
    print("🔍 检查Python版本...")
    version = sys.version_info
    if version.major >= 3 and version.minor >= 10:
        print(f"✅ Python {version.major}.{version.minor}.{version.micro} - 符合要求")
        return True
    else:
        print(f"❌ Python {version.major}.{version.minor}.{version.micro} - 需要Python 3.10或更高版本")
        return False

def check_required_packages():
    """检查必需的Python包"""
    print("\n🔍 检查Python依赖包...")
    
    required_packages = [
        'aiohttp',
        'aiofiles',
        'psutil',
        'cv2',
        'numpy',
        'PIL',
        'torch',
        'transformers'
    ]
    
    missing_packages = []
    
    for package in required_packages:
        try:
            if package == 'cv2':
                importlib.import_module('cv2')
            elif package == 'PIL':
                importlib.import_module('PIL')
            else:
                importlib.import_module(package)
            print(f"✅ {package} - 已安装")
        except ImportError:
            print(f"❌ {package} - 未安装")
            missing_packages.append(package)
    
    if missing_packages:
        print(f"\n📦 缺少的包: {', '.join(missing_packages)}")
        print("请运行: pip install -r requirements.txt")
        return False
    
    return True

def check_ffmpeg():
    """检查FFmpeg安装"""
    print("\n🔍 检查FFmpeg...")
    
    ffmpeg_path = shutil.which('ffmpeg')
    if not ffmpeg_path:
        print("❌ FFmpeg - 未找到")
        print("请安装FFmpeg:")
        print("  Ubuntu/Debian: sudo apt install ffmpeg")
        print("  macOS: brew install ffmpeg")
        print("  Windows: 从 https://ffmpeg.org/download.html 下载")
        return False
    
    try:
        result = subprocess.run(['ffmpeg', '-version'], 
                              capture_output=True, text=True)
        if result.returncode == 0:
            version_line = result.stdout.split('\n')[0]
            print(f"✅ FFmpeg - {version_line}")
            return True
        else:
            print("❌ FFmpeg - 无法获取版本信息")
            return False
    except Exception as e:
        print(f"❌ FFmpeg - 检查失败: {e}")
        return False

def check_system_resources():
    """检查系统资源"""
    print("\n🔍 检查系统资源...")
    
    # CPU信息
    cpu_count = psutil.cpu_count(logical=False)
    print(f"  CPU核心数: {cpu_count}")
    
    # 内存信息
    memory = psutil.virtual_memory()
    total_gb = memory.total / (1024**3)
    available_gb = memory.available / (1024**3)
    
    print(f"  总内存: {total_gb:.1f} GB")
    print(f"  可用内存: {available_gb:.1f} GB")
    
    if total_gb < 8:
        print("⚠️  警告: 建议至少有8GB内存")
    else:
        print("✅ 内存充足")
    
    # 磁盘空间
    disk = psutil.disk_usage('/')
    disk_gb = disk.free / (1024**3)
    print(f"  可用磁盘空间: {disk_gb:.1f} GB")
    
    if disk_gb < 10:
        print("⚠️  警告: 建议至少有10GB可用磁盘空间")
    else:
        print("✅ 磁盘空间充足")
    
    return True

def check_gpu():
    """检查GPU和CUDA"""
    print("\n🔍 检查GPU支持...")
    
    try:
        import torch
        if torch.cuda.is_available():
            gpu_count = torch.cuda.device_count()
            current_device = torch.cuda.current_device()
            gpu_name = torch.cuda.get_device_name(current_device)
            
            print(f"✅ CUDA可用")
            print(f"  GPU数量: {gpu_count}")
            print(f"  当前GPU: {gpu_name}")
            
            # 检查CUDA版本
            cuda_version = torch.version.cuda
            print(f"  CUDA版本: {cuda_version}")
            
            return True
        else:
            print("ℹ️  CUDA不可用，将使用CPU模式")
            return True  # CPU模式也可以工作
            
    except ImportError:
        print("ℹ️  PyTorch未安装，无法检查GPU")
        return True  # 不阻止后续检查

def check_network_ports():
    """检查网络端口"""
    print("\n🔍 检查网络端口...")
    
    # 检查常用端口是否被占用
    ports_to_check = [8080, 8081, 5000, 3000]
    
    for port in ports_to_check:
        try:
            import socket
            sock = socket.socket(socket.AF_INET, socket.SOCK_STREAM)
            result = sock.connect_ex(('127.0.0.1', port))
            sock.close()
            
            if result == 0:
                print(f"⚠️  端口 {port} 已被占用")
            else:
                print(f"✅ 端口 {port} 可用")
                
        except Exception as e:
            print(f"❌ 检查端口 {port} 失败: {e}")
    
    return True

def check_file_permissions():
    """检查文件权限"""
    print("\n🔍 检查文件权限...")
    
    # 检查当前目录是否可写
    current_dir = Path.cwd()
    test_file = current_dir / '.permission_test'
    
    try:
        test_file.touch()
        test_file.unlink()
        print("✅ 当前目录可写")
        return True
    except Exception as e:
        print(f"❌ 当前目录不可写: {e}")
        return False

def main():
    """主函数"""
    print("🚀 AI视频处理系统 - 环境检查")
    print("=" * 50)
    
    checks = [
        check_python_version(),
        check_required_packages(),
        check_ffmpeg(),
        check_system_resources(),
        check_gpu(),
        check_network_ports(),
        check_file_permissions()
    ]
    
    print("\n" + "=" * 50)
    print("📋 检查结果汇总:")
    
    passed = sum(checks)
    total = len(checks)
    
    print(f"通过: {passed}/{total}")
    
    if passed == total:
        print("🎉 环境检查通过！系统可以正常运行。")
        print("\n下一步:")
        print("1. 运行: python server.py")
        print("2. 打开浏览器访问: http://localhost:8080")
    else:
        print("⚠️  环境检查未完全通过，请修复上述问题后再运行系统。")
        sys.exit(1)

if __name__ == '__main__':
    main()
#include <iostream>
#include <string>
#include <memory>
#include <csignal>
#include <atomic>
#include "cpp_video_processor.h"

#ifdef _WIN32
#include <windows.h>
#include <winsock2.h>
#include <ws2tcpip.h>
#else
#include <sys/socket.h>
#include <netinet/in.h>
#include <unistd.h>
#endif

std::atomic<bool> g_running{true};
std::unique_ptr<VideoProcessor::VideoProcessorManager> g_processorManager;

void signalHandler(int signal) {
    std::cout << "\nReceived signal " << signal << ", shutting down gracefully..." << std::endl;
    g_running = false;
    if (g_processorManager) {
        g_processorManager->stop();
    }
}

void printUsage() {
    std::cout << "AI Video Processing System" << std::endl;
    std::cout << "Usage:" << std::endl;
    std::cout << "  video_processor [options]" << std::endl;
    std::cout << "\nOptions:" << std::endl;
    std::cout << "  -i, --input <path>       Input video file path" << std::endl;
    std::cout << "  -o, --output <path>      Output directory path" << std::endl;
    std::cout << "  -m, --model <path>       AI model path" << std::endl;
    std::cout << "  -t, --type <type>        Processing type (style_transfer, sketch)" << std::endl;
    std::cout << "  -f, --fps <fps>          Frame rate (default: 30)" << std::endl;
    std::cout << "  -q, --quality <quality>  Output quality 1-100 (default: 95)" << std::endl;
    std::cout << "  -w, --workers <num>      Number of worker threads (default: 4)" << std::endl;
    std::cout << "  -s, --server             Start in server mode" << std::endl;
    std::cout << "  -p, --port <port>        Server port (default: 8080)" << std::endl;
    std::cout << "  -h, --help               Show this help message" << std::endl;
}

void statusCallback(const VideoProcessor::ProcessingStatus& status) {
    std::cout << "[Task: " << status.taskId << "] " 
              << "Status: " << status.status 
              << " | Progress: " << status.progress << "%"
              << " | Stage: " << status.currentStage 
              << " | Frames: " << status.processedFrames << "/" << status.totalFrames
              << std::endl;
}

void runCommandLineMode(int argc, char* argv[]) {
    VideoProcessor::ProcessingTask task;
    int numWorkers = 4;
    
    // 解析命令行参数
    for (int i = 1; i < argc; i++) {
        std::string arg = argv[i];
        if ((arg == "-i" || arg == "--input") && i + 1 < argc) {
            task.inputPath = argv[++i];
        } else if ((arg == "-o" || arg == "--output") && i + 1 < argc) {
            task.outputPath = argv[++i];
        } else if ((arg == "-m" || arg == "--model") && i + 1 < argc) {
            task.aiModel = argv[++i];
        } else if ((arg == "-t" || arg == "--type") && i + 1 < argc) {
            task.processingType = argv[++i];
        } else if ((arg == "-f" || arg == "--fps") && i + 1 < argc) {
            task.frameRate = std::stoi(argv[++i]);
        } else if ((arg == "-q" || arg == "--quality") && i + 1 < argc) {
            task.quality = std::stoi(argv[++i]);
        } else if ((arg == "-w" || arg == "--workers") && i + 1 < argc) {
            numWorkers = std::stoi(argv[++i]);
        } else if (arg == "-h" || arg == "--help") {
            printUsage();
            return;
        }
    }
    
    if (task.inputPath.empty() || task.outputPath.empty()) {
        std::cerr << "Error: Input and output paths are required" << std::endl;
        printUsage();
        return;
    }
    
    // 创建处理器管理器
    g_processorManager = std::make_unique<VideoProcessor::VideoProcessorManager>(numWorkers);
    g_processorManager->setStatusCallback(statusCallback);
    g_processorManager->start();
    
    // 提交任务
    std::string taskId = g_processorManager->submitTask(task);
    std::cout << "Submitted task: " << taskId << std::endl;
    
    // 等待任务完成
    while (g_running) {
        auto status = g_processorManager->getTaskStatus(taskId);
        
        if (status.status == "completed") {
            std::cout << "Task completed successfully!" << std::endl;
            break;
        } else if (status.status == "failed") {
            std::cout << "Task failed: " << status.currentStage << std::endl;
            break;
        }
        
        std::this_thread::sleep_for(std::chrono::seconds(1));
    }
    
    g_processorManager->stop();
}

void runServerMode(int port) {
    std::cout << "Starting server on port " << port << "..." << std::endl;
    
    // 创建处理器管理器
    g_processorManager = std::make_unique<VideoProcessor::VideoProcessorManager>();
    g_processorManager->setStatusCallback(statusCallback);
    g_processorManager->start();
    
    // 简单的HTTP服务器实现
#ifdef _WIN32
    WSADATA wsaData;
    WSAStartup(MAKEWORD(2, 2), &wsaData);
    
    SOCKET serverSocket = socket(AF_INET, SOCK_STREAM, 0);
    if (serverSocket == INVALID_SOCKET) {
        std::cerr << "Failed to create socket" << std::endl;
        return;
    }
    
    sockaddr_in serverAddr;
    serverAddr.sin_family = AF_INET;
    serverAddr.sin_addr.s_addr = INADDR_ANY;
    serverAddr.sin_port = htons(port);
    
    if (bind(serverSocket, (sockaddr*)&serverAddr, sizeof(serverAddr)) == SOCKET_ERROR) {
        std::cerr << "Failed to bind socket" << std::endl;
        closesocket(serverSocket);
        WSACleanup();
        return;
    }
    
    if (listen(serverSocket, SOMAXCONN) == SOCKET_ERROR) {
        std::cerr << "Failed to listen on socket" << std::endl;
        closesocket(serverSocket);
        WSACleanup();
        return;
    }
    
    std::cout << "Server listening on port " << port << std::endl;
    
    while (g_running) {
        SOCKET clientSocket = accept(serverSocket, nullptr, nullptr);
        if (clientSocket == INVALID_SOCKET) {
            continue;
        }
        
        // 处理客户端请求
        char buffer[1024];
        int bytesReceived = recv(clientSocket, buffer, sizeof(buffer) - 1, 0);
        if (bytesReceived > 0) {
            buffer[bytesReceived] = '\0';
            std::cout << "Received request: " << buffer << std::endl;
            
            // 简单的HTTP响应
            std::string response = "HTTP/1.1 200 OK\r\n"
                                 "Content-Type: application/json\r\n\r\n"
                                 "{\"status\": \"ok\", \"message\": \"Server running\"}\r\n";
            
            send(clientSocket, response.c_str(), response.length(), 0);
        }
        
        closesocket(clientSocket);
    }
    
    closesocket(serverSocket);
    WSACleanup();
    
#else
    // Linux服务器实现
    int serverSocket = socket(AF_INET, SOCK_STREAM, 0);
    if (serverSocket < 0) {
        std::cerr << "Failed to create socket" << std::endl;
        return;
    }
    
    int opt = 1;
    setsockopt(serverSocket, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));
    
    sockaddr_in serverAddr;
    serverAddr.sin_family = AF_INET;
    serverAddr.sin_addr.s_addr = INADDR_ANY;
    serverAddr.sin_port = htons(port);
    
    if (bind(serverSocket, (sockaddr*)&serverAddr, sizeof(serverAddr)) < 0) {
        std::cerr << "Failed to bind socket" << std::endl;
        close(serverSocket);
        return;
    }
    
    if (listen(serverSocket, SOMAXCONN) < 0) {
        std::cerr << "Failed to listen on socket" << std::endl;
        close(serverSocket);
        return;
    }
    
    std::cout << "Server listening on port " << port << std::endl;
    
    while (g_running) {
        int clientSocket = accept(serverSocket, nullptr, nullptr);
        if (clientSocket < 0) {
            continue;
        }
        
        char buffer[1024];
        int bytesReceived = read(clientSocket, buffer, sizeof(buffer) - 1);
        if (bytesReceived > 0) {
            buffer[bytesReceived] = '\0';
            std::cout << "Received request: " << buffer << std::endl;
            
            std::string response = "HTTP/1.1 200 OK\r\n"
                                 "Content-Type: application/json\r\n\r\n"
                                 "{\"status\": \"ok\", \"message\": \"Server running\"}\r\n";
            
            write(clientSocket, response.c_str(), response.length());
        }
        
        close(clientSocket);
    }
    
    close(serverSocket);
#endif
    
    g_processorManager->stop();
}

int main(int argc, char* argv[]) {
    // 设置信号处理
    std::signal(SIGINT, signalHandler);
    std::signal(SIGTERM, signalHandler);
    
    // 检查是否在服务器模式下运行
    bool serverMode = false;
    int port = 8080;
    
    for (int i = 1; i < argc; i++) {
        std::string arg = argv[i];
        if (arg == "-s" || arg == "--server") {
            serverMode = true;
        } else if ((arg == "-p" || arg == "--port") && i + 1 < argc) {
            port = std::stoi(argv[++i]);
        } else if (arg == "-h" || arg == "--help") {
            printUsage();
            return 0;
        }
    }
    
    try {
        if (serverMode) {
            runServerMode(port);
        } else {
            runCommandLineMode(argc, argv);
        }
    } catch (const std::exception& e) {
        std::cerr << "Error: " << e.what() << std::endl;
        return 1;
    }
    
    return 0;
}
#include "cpp_video_processor.h"
#include <fstream>
#include <sstream>
#include <random>
#include <algorithm>
#ifdef _WIN32
#include <windows.h>
#include <psapi.h>
#include <intrin.h>
#else
#include <unistd.h>
#include <sys/stat.h>
#include <sys/types.h>
#endif

namespace VideoProcessor {

    // ThreadSafeQueue implementation
    void ThreadSafeQueue::push(const ProcessingTask& task) {
        std::lock_guard<std::mutex> lock(mutex_);
        queue_.push(task);
        cv_.notify_one();
    }

    bool ThreadSafeQueue::pop(ProcessingTask& task) {
        std::unique_lock<std::mutex> lock(mutex_);
        cv_.wait(lock, [this] { return !queue_.empty() || shutdown_.load(); });
        
        if (shutdown_.load() && queue_.empty()) {
            return false;
        }
        
        task = std::move(queue_.front());
        queue_.pop();
        return true;
    }

    void ThreadSafeQueue::shutdown() {
        shutdown_.store(true);
        cv_.notify_all();
    }

    bool ThreadSafeQueue::isEmpty() const {
        std::lock_guard<std::mutex> lock(mutex_);
        return queue_.empty();
    }

    size_t ThreadSafeQueue::size() const {
        std::lock_guard<std::mutex> lock(mutex_);
        return queue_.size();
    }

    // FrameExtractor implementation
    bool FrameExtractor::extractFrames(const std::string& videoPath, 
                                      const std::string& outputDir, 
                                      int fps) {
        std::filesystem::create_directories(outputDir);
        
        std::string cmd = "ffmpeg -i \"" + videoPath + "\" -vf fps=" + 
                         std::to_string(fps) + " \"" + outputDir + "/frame_%06d.png\"";
        
        int result = system(cmd.c_str());
        return result == 0;
    }

    bool FrameExtractor::getVideoInfo(const std::string& videoPath, 
                                     int& width, int& height, 
                                     int& duration, int& frameCount) {
        std::string cmd = "ffprobe -v error -select_streams v:0 "
                         "-show_entries stream=width,height,duration,r_frame_rate "
                         "-of csv=p=0 \"" + videoPath + "\"";
        
        FILE* pipe = _popen(cmd.c_str(), "r");
        if (!pipe) return false;
        
        char buffer[128];
        std::string result = "";
        while (fgets(buffer, 128, pipe)) {
            result += buffer;
        }
        _pclose(pipe);
        
        // Parse output format: width,height,duration,r_frame_rate
        std::istringstream iss(result);
        std::string token;
        std::vector<std::string> tokens;
        
        while (std::getline(iss, token, ',')) {
            tokens.push_back(token);
        }
        
        if (tokens.size() >= 4) {
            width = std::stoi(tokens[0]);
            height = std::stoi(tokens[1]);
            duration = std::stoi(std::stod(tokens[2]));
            
            // Parse frame rate (format: 30/1)
            std::string fpsStr = tokens[3];
            size_t slashPos = fpsStr.find('/');
            if (slashPos != std::string::npos) {
                int numerator = std::stoi(fpsStr.substr(0, slashPos));
                int denominator = std::stoi(fpsStr.substr(slashPos + 1));
                int fps = numerator / denominator;
                frameCount = duration * fps;
            }
            return true;
        }
        
        return false;
    }

    // AIProcessor implementation
    bool AIProcessor::processFrames(const std::string& inputDir,
                                   const std::string& outputDir,
                                   const std::string& aiModel,
                                   const std::string& processingType,
                                   std::atomic<int>& progress,
                                   const std::atomic<bool>& cancel) {
        
        std::filesystem::create_directories(outputDir);
        
        std::vector<std::string> frameFiles;
        for (const auto& entry : std::filesystem::directory_iterator(inputDir)) {
            if (entry.path().extension() == ".png" || 
                entry.path().extension() == ".jpg" || 
                entry.path().extension() == ".jpeg") {
                frameFiles.push_back(entry.path().string());
            }
        }
        
        std::sort(frameFiles.begin(), frameFiles.end());
        
        int totalFrames = frameFiles.size();
        progress = 0;
        
        for (size_t i = 0; i < frameFiles.size() && !cancel.load(); ++i) {
            const std::string& inputPath = frameFiles[i];
            std::string outputPath = outputDir + "/frame_" + 
                                   std::to_string(i + 1) + ".png";
            
            bool success = false;
            if (processingType == "style_transfer") {
                success = applyStyleTransfer(inputPath, outputPath, aiModel);
            } else if (processingType == "sketch") {
                success = applySketchEffect(inputPath, outputPath);
            } else {
                // 默认处理：复制原始帧
                std::ifstream src(inputPath, std::ios::binary);
                std::ofstream dst(outputPath, std::ios::binary);
                dst << src.rdbuf();
                success = true;
            }
            
            if (!success) {
                std::cerr << "Failed to process frame: " << inputPath << std::endl;
            }
            
            progress = static_cast<int>((i + 1) * 100 / totalFrames);
        }
        
        return !cancel.load();
    }

    bool AIProcessor::applyStyleTransfer(const std::string& inputPath,
                                        const std::string& outputPath,
                                        const std::string& modelPath) {
        // 这里应该调用实际的AI模型进行风格转换
        // 目前使用简单的图像复制作为占位符
        std::ifstream src(inputPath, std::ios::binary);
        std::ofstream dst(outputPath, std::ios::binary);
        
        if (!src || !dst) {
            return false;
        }
        
        dst << src.rdbuf();
        return true;
    }

    bool AIProcessor::applySketchEffect(const std::string& inputPath,
                                       const std::string& outputPath) {
        // 这里应该调用实际的素描效果处理
        // 目前使用简单的图像复制作为占位符
        std::ifstream src(inputPath, std::ios::binary);
        std::ofstream dst(outputPath, std::ios::binary);
        
        if (!src || !dst) {
            return false;
        }
        
        dst << src.rdbuf();
        return true;
    }

    // VideoComposer implementation
    bool VideoComposer::composeVideo(const std::string& framesDir,
                                    const std::string& outputPath,
                                    int fps,
                                    bool includeAudio,
                                    const std::string& originalVideo) {
        
        std::string cmd = "ffmpeg -r " + std::to_string(fps) + 
                         " -i \"" + framesDir + "/frame_%06d.png\"";
        
        if (includeAudio && !originalVideo.empty()) {
            cmd += " -i \"" + originalVideo + "\" -c:v libx264 -c:a aac -strict experimental";
        } else {
            cmd += " -c:v libx264";
        }
        
        cmd += " \"" + outputPath + "\"";
        
        int result = system(cmd.c_str());
        return result == 0;
    }

    // ProcessingWorker implementation
    ProcessingWorker::ProcessingWorker(ThreadSafeQueue& queue, 
                                      std::atomic<bool>& shutdown,
                                      std::function<void(const ProcessingStatus&)> callback)
        : taskQueue_(queue), shutdown_(shutdown), statusCallback_(callback) {
    }

    ProcessingWorker::~ProcessingWorker() {
        if (workerThread_.joinable()) {
            workerThread_.join();
        }
    }

    void ProcessingWorker::start() {
        workerThread_ = std::thread(&ProcessingWorker::run, this);
    }

    void ProcessingWorker::stop() {
        if (workerThread_.joinable()) {
            workerThread_.join();
        }
    }

    void ProcessingWorker::run() {
        while (!shutdown_.load()) {
            ProcessingTask task;
            if (taskQueue_.pop(task)) {
                auto status = processTask(task);
                if (statusCallback_) {
                    statusCallback_(status);
                }
            }
        }
    }

    ProcessingStatus ProcessingWorker::processTask(const ProcessingTask& task) {
        ProcessingStatus status;
        status.taskId = "task_" + std::to_string(
            std::chrono::steady_clock::now().time_since_epoch().count());
        status.status = "processing";
        status.currentStage = "Initializing";
        
        if (statusCallback_) {
            statusCallback_(status);
        }
        
        // 阶段1：提取帧
        status.currentStage = "Extracting Frames";
        std::string framesDir = task.outputPath + "/frames";
        
        if (!FrameExtractor::extractFrames(task.inputPath, framesDir, task.frameRate)) {
            status.status = "failed";
            status.currentStage = "Frame extraction failed";
            status.endTime = std::chrono::steady_clock::now();
            return status;
        }
        
        // 获取帧数量
        int frameCount = 0;
        for (const auto& entry : std::filesystem::directory_iterator(framesDir)) {
            if (entry.path().extension() == ".png") {
                frameCount++;
            }
        }
        status.totalFrames = frameCount;
        status.processedFrames = 0;
        
        if (statusCallback_) {
            statusCallback_(status);
        }
        
        // 阶段2：AI处理
        status.currentStage = "AI Processing";
        std::string processedDir = task.outputPath + "/processed";
        std::atomic<int> progress{0};
        std::atomic<bool> cancel{false};
        
        if (!AIProcessor::processFrames(framesDir, processedDir, task.aiModel, 
                                       task.processingType, progress, cancel)) {
            status.status = "failed";
            status.currentStage = "AI processing failed";
            status.endTime = std::chrono::steady_clock::now();
            return status;
        }
        
        status.processedFrames = frameCount;
        status.progress = 100;
        
        if (statusCallback_) {
            statusCallback_(status);
        }
        
        // 阶段3：合成视频
        status.currentStage = "Composing Video";
        std::string outputVideo = task.outputPath + "/output.mp4";
        
        if (!VideoComposer::composeVideo(processedDir, outputVideo, 
                                        task.frameRate, task.enableAudio, 
                                        task.inputPath)) {
            status.status = "failed";
            status.currentStage = "Video composition failed";
            status.endTime = std::chrono::steady_clock::now();
            return status;
        }
        
        status.status = "completed";
        status.currentStage = "Processing completed";
        status.endTime = std::chrono::steady_clock::now();
        
        return status;
    }

    // VideoProcessorManager implementation
    VideoProcessorManager::VideoProcessorManager(int numWorkers) {
        for (int i = 0; i < numWorkers; ++i) {
            workers_.emplace_back(std::make_unique<ProcessingWorker>(
                taskQueue_, shutdown_, 
                [this](const ProcessingStatus& status) {
                    this->onStatusUpdate(status);
                }
            ));
        }
    }

    VideoProcessorManager::~VideoProcessorManager() {
        stop();
    }

    void VideoProcessorManager::start() {
        for (auto& worker : workers_) {
            worker->start();
        }
    }

    void VideoProcessorManager::stop() {
        shutdown_.store(true);
        taskQueue_.shutdown();
        
        for (auto& worker : workers_) {
            worker->stop();
        }
    }

    std::string VideoProcessorManager::submitTask(const ProcessingTask& task) {
        std::string taskId = generateTaskId();
        
        ProcessingStatus initialStatus;
        initialStatus.taskId = taskId;
        initialStatus.status = "queued";
        initialStatus.currentStage = "Waiting in queue";
        
        {
            std::lock_guard<std::mutex> lock(statusMutex_);
            taskStatuses_[taskId] = initialStatus;
        }
        
        taskQueue_.push(task);
        activeTasks_++;
        
        return taskId;
    }

    bool VideoProcessorManager::cancelTask(const std::string& taskId) {
        // 实现任务取消逻辑
        return false;
    }

    ProcessingStatus VideoProcessorManager::getTaskStatus(const std::string& taskId) {
        std::lock_guard<std::mutex> lock(statusMutex_);
        auto it = taskStatuses_.find(taskId);
        if (it != taskStatuses_.end()) {
            return it->second;
        }
        return ProcessingStatus();
    }

    std::vector<ProcessingStatus> VideoProcessorManager::getAllTaskStatuses() {
        std::lock_guard<std::mutex> lock(statusMutex_);
        std::vector<ProcessingStatus> statuses;
        for (const auto& pair : taskStatuses_) {
            statuses.push_back(pair.second);
        }
        return statuses;
    }

    void VideoProcessorManager::setStatusCallback(std::function<void(const ProcessingStatus&)> callback) {
        defaultStatusCallback_ = callback;
    }

    int VideoProcessorManager::getActiveTaskCount() const {
        return activeTasks_.load();
    }

    int VideoProcessorManager::getQueueSize() const {
        return taskQueue_.size();
    }

    void VideoProcessorManager::onStatusUpdate(const ProcessingStatus& status) {
        {
            std::lock_guard<std::mutex> lock(statusMutex_);
            taskStatuses_[status.taskId] = status;
            
            if (status.status == "completed" || status.status == "failed") {
                activeTasks_--;
            }
        }
        
        if (defaultStatusCallback_) {
            defaultStatusCallback_(status);
        }
    }

    std::string VideoProcessorManager::generateTaskId() {
        auto now = std::chrono::steady_clock::now();
        auto timestamp = std::chrono::duration_cast<std::chrono::milliseconds>(
            now.time_since_epoch()).count();
        
        static std::atomic<int> counter{0};
        return "task_" + std::to_string(timestamp) + "_" + 
               std::to_string(counter++);
    }

    // SystemMonitor implementation
    double SystemMonitor::getCPUUsage() {
        #ifdef _WIN32
        static ULARGE_INTEGER lastCPU, lastSysCPU, lastUserCPU;
        FILETIME ftime, fsys, fuser;
        ULARGE_INTEGER now, sys, user;
        double percent;
        
        GetSystemTimeAsFileTime(&ftime);
        memcpy(&now, &ftime, sizeof(FILETIME));
        
        GetProcessTimes(GetCurrentProcess(), &ftime, &ftime, &fsys, &fuser);
        memcpy(&sys, &fsys, sizeof(FILETIME));
        memcpy(&user, &fuser, sizeof(FILETIME));
        
        percent = (sys.QuadPart - lastSysCPU.QuadPart) +
                 (user.QuadPart - lastUserCPU.QuadPart);
        percent /= (now.QuadPart - lastCPU.QuadPart);
        percent /= 100;
        
        lastCPU = now;
        lastUserCPU = user;
        lastSysCPU = sys;
        
        return percent;
        #else
        return 0.0; // Linux实现需要读取/proc/stat
        #endif
    }

    double SystemMonitor::getMemoryUsage() {
        #ifdef _WIN32
        PROCESS_MEMORY_COUNTERS pmc;
        if (GetProcessMemoryInfo(GetCurrentProcess(), &pmc, sizeof(pmc))) {
            return pmc.WorkingSetSize / 1024.0 / 1024.0; // MB
        }
        return 0.0;
        #else
        return 0.0; // Linux实现需要读取/proc/meminfo
        #endif
    }

    int SystemMonitor::getAvailableThreads() {
        #ifdef _WIN32
        SYSTEM_INFO sysInfo;
        GetSystemInfo(&sysInfo);
        return sysInfo.dwNumberOfProcessors;
        #else
        return sysconf(_SC_NPROCESSORS_ONLN);
        #endif
    }

    std::string SystemMonitor::getSystemInfo() {
        std::string info = "System Information:\n";
        info += "CPU Usage: " + std::to_string(getCPUUsage()) + "%\n";
        info += "Memory Usage: " + std::to_string(getMemoryUsage()) + " MB\n";
        info += "Available Threads: " + std::to_string(getAvailableThreads()) + "\n";
        return info;
    }

} // namespace VideoProcessor
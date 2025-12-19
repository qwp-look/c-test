#ifndef VIDEO_PROCESSOR_H
#define VIDEO_PROCESSOR_H

#include <iostream>
#include <vector>
#include <string>
#include <thread>
#include <mutex>
#include <queue>
#include <condition_variable>
#include <atomic>
#include <memory>
#include <chrono>
#include <filesystem>

namespace VideoProcessor {

    struct ProcessingTask {
        std::string inputPath;
        std::string outputPath;
        std::string aiModel;
        std::string processingType;
        int frameRate;
        int quality;
        bool enableAudio;
        
        ProcessingTask() : frameRate(30), quality(95), enableAudio(true) {}
    };

    struct ProcessingStatus {
        std::string taskId;
        std::string status;
        int progress;
        int totalFrames;
        int processedFrames;
        std::string currentStage;
        std::chrono::steady_clock::time_point startTime;
        std::chrono::steady_clock::time_point endTime;
        
        ProcessingStatus() : progress(0), totalFrames(0), processedFrames(0) {
            startTime = std::chrono::steady_clock::now();
        }
    };

    class ThreadSafeQueue {
    private:
        std::queue<ProcessingTask> queue_;
        std::mutex mutex_;
        std::condition_variable cv_;
        std::atomic<bool> shutdown_{false};

    public:
        void push(const ProcessingTask& task);
        bool pop(ProcessingTask& task);
        void shutdown();
        bool isEmpty() const;
        size_t size() const;
    };

    class FrameExtractor {
    public:
        static bool extractFrames(const std::string& videoPath, 
                                 const std::string& outputDir, 
                                 int fps = 30);
        static bool getVideoInfo(const std::string& videoPath, 
                                int& width, int& height, 
                                int& duration, int& frameCount);
    };

    class AIProcessor {
    public:
        static bool processFrames(const std::string& inputDir,
                                 const std::string& outputDir,
                                 const std::string& aiModel,
                                 const std::string& processingType,
                                 std::atomic<int>& progress,
                                 const std::atomic<bool>& cancel);
        
        static bool applyStyleTransfer(const std::string& inputPath,
                                      const std::string& outputPath,
                                      const std::string& modelPath);
        
        static bool applySketchEffect(const std::string& inputPath,
                                     const std::string& outputPath);
    };

    class VideoComposer {
    public:
        static bool composeVideo(const std::string& framesDir,
                                const std::string& outputPath,
                                int fps,
                                bool includeAudio,
                                const std::string& originalVideo);
    };

    class ProcessingWorker {
    private:
        std::thread workerThread_;
        ThreadSafeQueue& taskQueue_;
        std::atomic<bool>& shutdown_;
        std::function<void(const ProcessingStatus&)> statusCallback_;
        
    public:
        ProcessingWorker(ThreadSafeQueue& queue, 
                        std::atomic<bool>& shutdown,
                        std::function<void(const ProcessingStatus&)> callback);
        ~ProcessingWorker();
        void start();
        void stop();
        
    private:
        void run();
        ProcessingStatus processTask(const ProcessingTask& task);
    };

    class VideoProcessorManager {
    private:
        std::vector<std::unique_ptr<ProcessingWorker>> workers_;
        ThreadSafeQueue taskQueue_;
        std::atomic<bool> shutdown_{false};
        std::atomic<int> activeTasks_{0};
        std::mutex statusMutex_;
        std::unordered_map<std::string, ProcessingStatus> taskStatuses_;
        
        std::function<void(const ProcessingStatus&)> defaultStatusCallback_;
        
    public:
        VideoProcessorManager(int numWorkers = 4);
        ~VideoProcessorManager();
        
        void start();
        void stop();
        
        std::string submitTask(const ProcessingTask& task);
        bool cancelTask(const std::string& taskId);
        ProcessingStatus getTaskStatus(const std::string& taskId);
        std::vector<ProcessingStatus> getAllTaskStatuses();
        
        void setStatusCallback(std::function<void(const ProcessingStatus&)> callback);
        
        int getActiveTaskCount() const;
        int getQueueSize() const;
        
    private:
        void onStatusUpdate(const ProcessingStatus& status);
        std::string generateTaskId();
    };

    class SystemMonitor {
    public:
        static double getCPUUsage();
        static double getMemoryUsage();
        static int getAvailableThreads();
        static std::string getSystemInfo();
    };

} // namespace VideoProcessor

#endif // VIDEO_PROCESSOR_H
// Global variables
let currentFile = null;
let currentTaskId = null;
let ws = null;
let systemStartTime = Date.now();

// Initialize application
document.addEventListener('DOMContentLoaded', function() {
    initializeEventListeners();
    initializeWebSocket();
    startSystemMonitoring();
    loadSystemInfo();
});

// Event Listeners
function initializeEventListeners() {
    // File upload
    const uploadArea = document.getElementById('uploadArea');
    const fileInput = document.getElementById('fileInput');
    const uploadBtn = document.getElementById('uploadBtn');
    
    uploadBtn.addEventListener('click', () => fileInput.click());
    fileInput.addEventListener('change', handleFileSelect);
    
    // Drag and drop
    uploadArea.addEventListener('dragover', handleDragOver);
    uploadArea.addEventListener('dragleave', handleDragLeave);
    uploadArea.addEventListener('drop', handleDrop);
    
    // Processing controls
    document.getElementById('startProcessing').addEventListener('click', startProcessing);
    document.getElementById('previewBtn').addEventListener('click', showPreview);
    document.getElementById('pauseBtn').addEventListener('click', pauseProcessing);
    document.getElementById('cancelBtn').addEventListener('click', cancelProcessing);
    
    // Quality slider
    const qualitySlider = document.getElementById('quality');
    const qualityValue = document.getElementById('qualityValue');
    qualitySlider.addEventListener('input', (e) => {
        qualityValue.textContent = e.target.value + '%';
    });
    
    // System info modal
    document.getElementById('systemInfoBtn').addEventListener('click', showSystemInfo);
    document.getElementById('closeModal').addEventListener('click', hideSystemInfo);
    document.getElementById('refreshQueue').addEventListener('click', refreshTaskQueue);
    
    // Modal close on background click
    document.getElementById('systemInfoModal').addEventListener('click', (e) => {
        if (e.target.id === 'systemInfoModal') {
            hideSystemInfo();
        }
    });
}

// File Handling
function handleFileSelect(event) {
    const file = event.target.files[0];
    if (file) {
        handleFile(file);
    }
}

function handleDragOver(event) {
    event.preventDefault();
    event.currentTarget.classList.add('dragover');
}

function handleDragLeave(event) {
    event.currentTarget.classList.remove('dragover');
}

function handleDrop(event) {
    event.preventDefault();
    event.currentTarget.classList.remove('dragover');
    
    const files = event.dataTransfer.files;
    if (files.length > 0) {
        const file = files[0];
        if (file.type.startsWith('video/')) {
            handleFile(file);
        } else {
            showNotification('请上传视频文件', 'error');
        }
    }
}

function handleFile(file) {
    currentFile = file;
    
    // Update UI
    document.getElementById('fileName').textContent = file.name;
    document.getElementById('fileSize').textContent = formatFileSize(file.size);
    
    // Show file info
    const fileInfo = document.getElementById('fileInfo');
    fileInfo.style.display = 'block';
    fileInfo.classList.add('fade-in');
    
    // Create video preview
    const videoPreview = document.getElementById('videoPreview');
    const url = URL.createObjectURL(file);
    videoPreview.src = url;
    
    // Get video metadata
    videoPreview.addEventListener('loadedmetadata', () => {
        document.getElementById('duration').textContent = formatDuration(videoPreview.duration);
        document.getElementById('resolution').textContent = `${videoPreview.videoWidth}x${videoPreview.videoHeight}`;
    });
    
    // Enable processing button
    document.getElementById('startProcessing').disabled = false;
}

// Processing Functions
async function startProcessing() {
    if (!currentFile) {
        showNotification('请先选择视频文件', 'error');
        return;
    }
    
    const processingOptions = {
        inputFile: currentFile,
        processingType: document.getElementById('processingType').value,
        aiModel: document.getElementById('aiModel').value,
        frameRate: parseInt(document.getElementById('frameRate').value),
        quality: parseInt(document.getElementById('quality').value),
        workers: parseInt(document.getElementById('workers').value),
        enableAudio: document.getElementById('enableAudio').checked
    };
    
    try {
        // Show progress section
        document.getElementById('progressSection').style.display = 'block';
        document.getElementById('progressSection').classList.add('fade-in');
        
        // Send processing request to server
        const formData = new FormData();
        formData.append('video', currentFile);
        formData.append('options', JSON.stringify(processingOptions));
        
        const response = await fetch('/api/process', {
            method: 'POST',
            body: formData
        });
        
        const result = await response.json();
        
        if (result.success) {
            currentTaskId = result.taskId;
            showNotification('处理任务已提交', 'success');
            updateTaskStatus(result.taskId);
        } else {
            showNotification('提交失败: ' + result.error, 'error');
        }
    } catch (error) {
        console.error('Processing error:', error);
        showNotification('处理请求失败', 'error');
    }
}

function pauseProcessing() {
    if (currentTaskId) {
        sendWebSocketMessage({
            type: 'pause_task',
            taskId: currentTaskId
        });
    }
}

function cancelProcessing() {
    if (currentTaskId) {
        if (confirm('确定要取消当前任务吗？')) {
            sendWebSocketMessage({
                type: 'cancel_task',
                taskId: currentTaskId
            });
        }
    }
}

function showPreview() {
    const processingType = document.getElementById('processingType').value;
    showNotification(`预览功能: ${processingType} 效果`, 'info');
    // 这里可以添加实际的预览逻辑
}

// WebSocket Communication
function initializeWebSocket() {
    const protocol = window.location.protocol === 'https:' ? 'wss:' : 'ws:';
    const wsUrl = `${protocol}//${window.location.host}/ws`;
    
    try {
        ws = new WebSocket(wsUrl);
        
        ws.onopen = () => {
            console.log('WebSocket connected');
            sendWebSocketMessage({
                type: 'client_connected',
                clientId: 'web_client'
            });
        };
        
        ws.onmessage = (event) => {
            const data = JSON.parse(event.data);
            handleWebSocketMessage(data);
        };
        
        ws.onclose = () => {
            console.log('WebSocket disconnected');
            // 尝试重新连接
            setTimeout(initializeWebSocket, 5000);
        };
        
        ws.onerror = (error) => {
            console.error('WebSocket error:', error);
        };
    } catch (error) {
        console.error('Failed to initialize WebSocket:', error);
    }
}

function sendWebSocketMessage(message) {
    if (ws && ws.readyState === WebSocket.OPEN) {
        ws.send(JSON.stringify(message));
    } else {
        console.warn('WebSocket is not connected');
    }
}

function handleWebSocketMessage(data) {
    switch (data.type) {
        case 'task_status':
            updateTaskProgress(data);
            break;
        case 'system_info':
            updateSystemInfo(data);
            break;
        case 'task_completed':
            onTaskCompleted(data);
            break;
        case 'task_failed':
            onTaskFailed(data);
            break;
        default:
            console.log('Unknown message type:', data.type);
    }
}

// Task Management
function updateTaskStatus(taskId) {
    // 定期获取任务状态
    const interval = setInterval(async () => {
        try {
            const response = await fetch(`/api/task/${taskId}/status`);
            const status = await response.json();
            
            updateTaskProgress(status);
            
            if (status.status === 'completed' || status.status === 'failed') {
                clearInterval(interval);
            }
        } catch (error) {
            console.error('Failed to get task status:', error);
            clearInterval(interval);
        }
    }, 1000);
}

function updateTaskProgress(status) {
    // Update progress UI
    document.getElementById('currentTaskId').textContent = `任务 ID: ${status.taskId || currentTaskId}`;
    document.getElementById('currentStage').textContent = status.currentStage || '处理中...';
    document.getElementById('progressFill').style.width = `${status.progress || 0}%`;
    document.getElementById('progressText').textContent = `${status.progress || 0}%`;
    document.getElementById('processedFrames').textContent = status.processedFrames || 0;
    document.getElementById('totalFrames').textContent = status.totalFrames || 0;
    
    // Calculate estimated time
    if (status.progress && status.progress > 0) {
        const elapsed = Date.now() - systemStartTime;
        const estimatedTotal = elapsed / (status.progress / 100);
        const remaining = estimatedTotal - elapsed;
        document.getElementById('estimatedTime').textContent = formatDuration(remaining / 1000);
    }
}

function refreshTaskQueue() {
    fetch('/api/tasks')
        .then(response => response.json())
        .then(tasks => {
            updateTaskList(tasks);
        })
        .catch(error => {
            console.error('Failed to fetch tasks:', error);
        });
}

function updateTaskList(tasks) {
    const taskList = document.getElementById('taskList');
    
    if (tasks.length === 0) {
        taskList.innerHTML = `
            <div class="empty-state">
                <i class="fas fa-inbox"></i>
                <p>暂无任务</p>
            </div>
        `;
        return;
    }
    
    taskList.innerHTML = tasks.map(task => `
        <div class="task-item">
            <div>
                <div class="task-id">${task.id}</div>
                <div style="font-size: 0.8rem; color: #6c757d;">
                    ${task.processingType} | ${new Date(task.createdAt).toLocaleString()}
                </div>
            </div>
            <div class="task-status ${task.status}">${getStatusText(task.status)}</div>
        </div>
    `).join('');
}

function onTaskCompleted(data) {
    showNotification('任务处理完成！', 'success');
    document.getElementById('currentStage').textContent = '处理完成';
    
    // 提供下载链接
    if (data.outputPath) {
        const downloadBtn = document.createElement('button');
        downloadBtn.className = 'btn btn-success';
        downloadBtn.innerHTML = '<i class="fas fa-download"></i> 下载结果';
        downloadBtn.onclick = () => window.open(data.outputPath, '_blank');
        
        document.querySelector('.task-actions').appendChild(downloadBtn);
    }
}

function onTaskFailed(data) {
    showNotification(`任务处理失败: ${data.error}`, 'error');
    document.getElementById('currentStage').textContent = '处理失败';
}

// System Monitoring
function startSystemMonitoring() {
    setInterval(() => {
        updateSystemMetrics();
        updateUptime();
    }, 1000);
}

async function updateSystemMetrics() {
    try {
        const response = await fetch('/api/system/metrics');
        const metrics = await response.json();
        
        // Update CPU usage
        document.getElementById('cpuUsage').textContent = `${metrics.cpuUsage.toFixed(1)}%`;
        document.getElementById('cpuFill').style.width = `${metrics.cpuUsage}%`;
        
        // Update memory usage
        document.getElementById('memoryUsage').textContent = `${metrics.memoryUsage.toFixed(0)} MB`;
        const memoryPercent = (metrics.memoryUsage / metrics.totalMemory) * 100;
        document.getElementById('memoryFill').style.width = `${memoryPercent}%`;
        
        // Update processing speed
        document.getElementById('processingSpeed').textContent = `${metrics.fps.toFixed(1)} FPS`;
        
        // Update task stats
        document.getElementById('activeTasks').textContent = `活跃任务: ${metrics.activeTasks}`;
        document.getElementById('queueSize').textContent = `队列大小: ${metrics.queueSize}`;
    } catch (error) {
        console.error('Failed to get system metrics:', error);
    }
}

function updateUptime() {
    const uptime = Date.now() - systemStartTime;
    document.getElementById('uptime').textContent = formatDuration(uptime / 1000);
}

async function loadSystemInfo() {
    try {
        const response = await fetch('/api/system/info');
        const info = await response.json();
        
        document.getElementById('osInfo').textContent = info.os;
        document.getElementById('cpuCores').textContent = info.cpuCores;
        document.getElementById('totalMemory').textContent = `${info.totalMemory} MB`;
        document.getElementById('availableMemory').textContent = `${info.availableMemory} MB`;
        document.getElementById('pythonVersion').textContent = info.pythonVersion;
        document.getElementById('ffmpegVersion').textContent = info.ffmpegVersion;
    } catch (error) {
        console.error('Failed to load system info:', error);
    }
}

// System Info Modal
function showSystemInfo() {
    document.getElementById('systemInfoModal').style.display = 'block';
    loadSystemInfo();
}

function hideSystemInfo() {
    document.getElementById('systemInfoModal').style.display = 'none';
}

// Utility Functions
function formatFileSize(bytes) {
    if (bytes === 0) return '0 Bytes';
    const k = 1024;
    const sizes = ['Bytes', 'KB', 'MB', 'GB'];
    const i = Math.floor(Math.log(bytes) / Math.log(k));
    return parseFloat((bytes / Math.pow(k, i)).toFixed(2)) + ' ' + sizes[i];
}

function formatDuration(seconds) {
    const hours = Math.floor(seconds / 3600);
    const minutes = Math.floor((seconds % 3600) / 60);
    const secs = Math.floor(seconds % 60);
    
    if (hours > 0) {
        return `${hours.toString().padStart(2, '0')}:${minutes.toString().padStart(2, '0')}:${secs.toString().padStart(2, '0')}`;
    } else {
        return `${minutes.toString().padStart(2, '0')}:${secs.toString().padStart(2, '0')}`;
    }
}

function getStatusText(status) {
    const statusMap = {
        'queued': '排队中',
        'processing': '处理中',
        'completed': '已完成',
        'failed': '失败'
    };
    return statusMap[status] || status;
}

function showNotification(message, type = 'info') {
    // Create notification element
    const notification = document.createElement('div');
    notification.className = `notification notification-${type}`;
    notification.innerHTML = `
        <div class="notification-content">
            <i class="fas ${getNotificationIcon(type)}"></i>
            <span>${message}</span>
        </div>
        <button class="notification-close">&times;</button>
    `;
    
    // Add styles
    notification.style.cssText = `
        position: fixed;
        top: 20px;
        right: 20px;
        background: white;
        border-radius: 8px;
        box-shadow: 0 4px 12px rgba(0, 0, 0, 0.15);
        padding: 16px 20px;
        display: flex;
        align-items: center;
        gap: 12px;
        z-index: 1000;
        max-width: 400px;
        animation: slideIn 0.3s ease;
    `;
    
    const content = notification.querySelector('.notification-content');
    content.style.cssText = `
        display: flex;
        align-items: center;
        gap: 12px;
        flex: 1;
    `;
    
    const icon = notification.querySelector('i');
    icon.style.cssText = `
        color: ${getNotificationColor(type)};
        font-size: 1.2rem;
    `;
    
    const closeBtn = notification.querySelector('.notification-close');
    closeBtn.style.cssText = `
        background: none;
        border: none;
        font-size: 1.5rem;
        color: #6c757d;
        cursor: pointer;
        padding: 0;
        margin-left: 8px;
    `;
    
    // Add to page
    document.body.appendChild(notification);
    
    // Auto remove after 5 seconds
    setTimeout(() => {
        if (notification.parentNode) {
            notification.style.animation = 'slideOut 0.3s ease';
            setTimeout(() => notification.remove(), 300);
        }
    }, 5000);
    
    // Close button
    closeBtn.addEventListener('click', () => {
        notification.style.animation = 'slideOut 0.3s ease';
        setTimeout(() => notification.remove(), 300);
    });
}

function getNotificationIcon(type) {
    const icons = {
        'success': 'fa-check-circle',
        'error': 'fa-exclamation-circle',
        'warning': 'fa-exclamation-triangle',
        'info': 'fa-info-circle'
    };
    return icons[type] || icons.info;
}

function getNotificationColor(type) {
    const colors = {
        'success': '#28a745',
        'error': '#dc3545',
        'warning': '#ffc107',
        'info': '#17a2b8'
    };
    return colors[type] || colors.info;
}

// Add CSS animations
const style = document.createElement('style');
style.textContent = `
    @keyframes slideIn {
        from {
            transform: translateX(100%);
            opacity: 0;
        }
        to {
            transform: translateX(0);
            opacity: 1;
        }
    }
    
    @keyframes slideOut {
        from {
            transform: translateX(0);
            opacity: 1;
        }
        to {
            transform: translateX(100%);
            opacity: 0;
        }
    }
`;
document.head.appendChild(style);
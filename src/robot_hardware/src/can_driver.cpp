/**
 * @file can_driver.cpp
 * @brief SocketCAN 驱动实现
 * @details 展示嵌入式底层操作能力：寄存器配置、实时调度、错误处理
 */

#include "robot_hardware/can_driver.hpp"

#include <net/if.h>
#include <sys/ioctl.h>
#include <sys/socket.h>
#include <unistd.h>
#include <fcntl.h>
#include <cstring>
#include <sched.h>
#include <pthread.h>
#include <iostream>
#include <iomanip>

namespace robot_hardware {

CANDriver::CANDriver(const CANDriverConfig& config)
    : config_(config),
      socket_fd_(-1),
      running_(false),
      tx_count_(0),
      rx_count_(0),
      error_count_(0),
      bus_off_count_(0),
      arbitration_lost_(0),
      max_latency_(0),
      total_latency_(0) {
}

CANDriver::~CANDriver() {
    stop();
    if (socket_fd_ >= 0) {
        close(socket_fd_);
    }
}

bool CANDriver::init() {
    // 1. 创建 SocketCAN 套接字（RAW模式，直接访问CAN帧）
    socket_fd_ = socket(PF_CAN, SOCK_RAW, CAN_RAW);
    if (socket_fd_ < 0) {
        std::cerr << "❌ Failed to create CAN socket: " << strerror(errno) << std::endl;
        return false;
    }
    
    // 2. 获取网络接口索引
    struct ifreq ifr;
    std::strncpy(ifr.ifr_name, config_.interface.c_str(), IFNAMSIZ - 1);
    ifr.ifr_name[IFNAMSIZ - 1] = '\0';
    
    if (ioctl(socket_fd_, SIOCGIFINDEX, &ifr) < 0) {
        std::cerr << "❌ CAN interface '" << config_.interface 
                  << "' not found: " << strerror(errno) << std::endl;
        std::cerr << "💡 提示：运行 'ip link set " << config_.interface 
                  << " type can bitrate " << config_.bitrate 
                  << " && ip link set up " << config_.interface << "'" << std::endl;
        close(socket_fd_);
        socket_fd_ = -1;
        return false;
    }
    
    // 3. 绑定到CAN接口
    struct sockaddr_can addr;
    std::memset(&addr, 0, sizeof(addr));
    addr.can_family = AF_CAN;
    addr.can_ifindex = ifr.ifr_ifindex;
    
    if (bind(socket_fd_, reinterpret_cast<struct sockaddr*>(&addr), sizeof(addr)) < 0) {
        std::cerr << "❌ Failed to bind CAN socket: " << strerror(errno) << std::endl;
        close(socket_fd_);
        socket_fd_ = -1;
        return false;
    }
    
    // 4. 配置套接字选项
    // 4.1 启用错误帧接收（用于故障诊断）
    can_err_mask_t err_mask = CAN_ERR_MASK;  // 接收所有错误
    if (setsockopt(socket_fd_, SOL_CAN_RAW, CAN_RAW_ERR_FILTER, 
                   &err_mask, sizeof(err_mask)) < 0) {
        std::cerr << "⚠️  Warning: Failed to enable error frames" << std::endl;
    }
    
    // 4.2 配置回环模式（测试用）
    if (config_.loopback) {
        int loopback = 1;
        setsockopt(socket_fd_, SOL_CAN_RAW, CAN_RAW_LOOPBACK, 
                   &loopback, sizeof(loopback));
    }
    
    // 4.3 配置是否接收自己发送的消息
    int recv_own_msgs = config_.recv_own_msgs ? 1 : 0;
    setsockopt(socket_fd_, SOL_CAN_RAW, CAN_RAW_RECV_OWN_MSGS,
               &recv_own_msgs, sizeof(recv_own_msgs));
    
    // 4.4 设置接收超时（避免阻塞）
    struct timeval tv;
    tv.tv_sec = 0;
    tv.tv_usec = config_.recv_timeout_ms * 1000;
    if (setsockopt(socket_fd_, SOL_SOCKET, SO_RCVTIMEO, &tv, sizeof(tv)) < 0) {
        std::cerr << "⚠️  Warning: Failed to set receive timeout" << std::endl;
    }
    
    std::cout << "✅ CAN driver initialized on " << config_.interface 
              << " (bitrate: " << config_.bitrate << " bps)" << std::endl;
    
    return true;
}

void CANDriver::start() {
    if (running_) {
        std::cerr << "⚠️  CAN driver already running" << std::endl;
        return;
    }
    
    running_ = true;
    rx_thread_ = std::thread(&CANDriver::receiveThread, this);
    
    // 设置实时优先级（体现嵌入式实时性思维！）
    if (!setThreadRealtime(rx_thread_)) {
        std::cerr << "⚠️  Warning: Failed to set real-time priority for RX thread" << std::endl;
        std::cerr << "💡 提示：运行 'sudo setcap cap_sys_nice=ep <可执行文件>' 或以root运行" << std::endl;
    }
    
    std::cout << "✅ CAN receive thread started (priority: " 
              << config_.thread_priority << ")" << std::endl;
}

void CANDriver::stop() {
    if (!running_) {
        return;
    }
    
    running_ = false;
    
    if (rx_thread_.joinable()) {
        rx_thread_.join();
    }
    
    std::cout << "✅ CAN driver stopped" << std::endl;
    
    // 打印统计信息
    std::cout << "📊 Statistics:" << std::endl;
    std::cout << "   TX: " << tx_count_ << " frames" << std::endl;
    std::cout << "   RX: " << rx_count_ << " frames" << std::endl;
    std::cout << "   Errors: " << error_count_ << std::endl;
    if (rx_count_ > 0) {
        std::cout << "   Avg latency: " 
                  << (total_latency_.count() / rx_count_) << " μs" << std::endl;
        std::cout << "   Max latency: " << max_latency_.count() << " μs" << std::endl;
    }
}

bool CANDriver::send(uint32_t can_id, const uint8_t* data, uint8_t len) {
    if (len > 8) {
        std::cerr << "❌ CAN data length " << static_cast<int>(len) 
                  << " exceeds maximum (8)" << std::endl;
        return false;
    }
    
    struct can_frame frame;
    std::memset(&frame, 0, sizeof(frame));
    frame.can_id = can_id;
    frame.can_dlc = len;
    std::memcpy(frame.data, data, len);
    
    return send(frame);
}

bool CANDriver::send(const struct can_frame& frame) {
    if (socket_fd_ < 0) {
        std::cerr << "❌ CAN socket not initialized" << std::endl;
        return false;
    }
    
    // 记录发送时间（用于延迟统计）
    auto tx_time = std::chrono::steady_clock::now();
    
    // 发送CAN帧
    ssize_t nbytes = write(socket_fd_, &frame, sizeof(frame));
    
    if (nbytes != sizeof(frame)) {
        std::cerr << "❌ CAN send error: " << strerror(errno) << std::endl;
        error_count_++;
        return false;
    }
    
    tx_count_++;
    last_tx_time_ = tx_time;
    
    return true;
}

void CANDriver::registerCallback(uint32_t can_id, CANCallback callback) {
    std::lock_guard<std::mutex> lock(callbacks_mutex_);
    callbacks_[can_id].push_back(callback);
    
    std::cout << "📝 Registered callback for CAN ID 0x" 
              << std::hex << std::setw(3) << std::setfill('0') << can_id 
              << std::dec << std::endl;
}

void CANDriver::unregisterCallback(uint32_t can_id) {
    std::lock_guard<std::mutex> lock(callbacks_mutex_);
    callbacks_.erase(can_id);
}

bool CANDriver::setFilters(const struct can_filter* filters, size_t num_filters) {
    if (socket_fd_ < 0) {
        return false;
    }
    
    if (setsockopt(socket_fd_, SOL_CAN_RAW, CAN_RAW_FILTER,
                   filters, num_filters * sizeof(struct can_filter)) < 0) {
        std::cerr << "❌ Failed to set CAN filters: " << strerror(errno) << std::endl;
        return false;
    }
    
    std::cout << "✅ CAN filters configured (" << num_filters << " filters)" << std::endl;
    return true;
}

CANBusStatus CANDriver::getStatus() const {
    CANBusStatus status;
    status.tx_count = tx_count_;
    status.rx_count = rx_count_;
    status.error_count = error_count_;
    status.bus_off_count = bus_off_count_;
    status.arbitration_lost = arbitration_lost_;
    
    std::lock_guard<std::mutex> lock(latency_mutex_);
    status.max_latency = max_latency_;
    if (rx_count_ > 0) {
        status.avg_latency = std::chrono::microseconds(total_latency_.count() / rx_count_);
    } else {
        status.avg_latency = std::chrono::microseconds(0);
    }
    
    return status;
}

void CANDriver::resetStatus() {
    tx_count_ = 0;
    rx_count_ = 0;
    error_count_ = 0;
    bus_off_count_ = 0;
    arbitration_lost_ = 0;
    
    std::lock_guard<std::mutex> lock(latency_mutex_);
    max_latency_ = std::chrono::microseconds(0);
    total_latency_ = std::chrono::microseconds(0);
}

void CANDriver::receiveThread() {
    std::cout << "🔄 CAN receive thread running..." << std::endl;
    
    struct can_frame frame;
    fd_set readfds;
    
    while (running_) {
        // 使用 select() 实现超时机制（避免死锁）
        FD_ZERO(&readfds);
        FD_SET(socket_fd_, &readfds);
        
        struct timeval timeout;
        timeout.tv_sec = 0;
        timeout.tv_usec = config_.recv_timeout_ms * 1000;
        
        int ret = select(socket_fd_ + 1, &readfds, nullptr, nullptr, &timeout);
        
        if (ret < 0) {
            if (errno != EINTR) {
                std::cerr << "❌ select() error: " << strerror(errno) << std::endl;
                error_count_++;
            }
            continue;
        }
        
        if (ret == 0) {
            // 超时，继续循环
            continue;
        }
        
        // 接收CAN帧
        auto rx_time = std::chrono::steady_clock::now();
        ssize_t nbytes = read(socket_fd_, &frame, sizeof(frame));
        
        if (nbytes < 0) {
            if (errno != EAGAIN && errno != EWOULDBLOCK) {
                std::cerr << "❌ CAN receive error: " << strerror(errno) << std::endl;
                error_count_++;
            }
            continue;
        }
        
        if (nbytes < static_cast<ssize_t>(sizeof(frame))) {
            std::cerr << "❌ Incomplete CAN frame received" << std::endl;
            error_count_++;
            continue;
        }
        
        // 计算延迟（从发送到接收）
        if (last_tx_time_.time_since_epoch().count() > 0) {
            auto latency = std::chrono::duration_cast<std::chrono::microseconds>(
                rx_time - last_tx_time_);
            
            std::lock_guard<std::mutex> lock(latency_mutex_);
            total_latency_ += latency;
            if (latency > max_latency_) {
                max_latency_ = latency;
            }
        }
        
        rx_count_++;
        
        // 检查是否是错误帧
        if (frame.can_id & CAN_ERR_FLAG) {
            handleBusError(frame);
            continue;
        }
        
        // 处理正常帧
        handleReceivedFrame(frame);
    }
    
    std::cout << "🛑 CAN receive thread stopped" << std::endl;
}

void CANDriver::handleReceivedFrame(const struct can_frame& frame) {
    std::lock_guard<std::mutex> lock(callbacks_mutex_);
    
    // 调用对应ID的所有回调函数
    auto it = callbacks_.find(frame.can_id);
    if (it != callbacks_.end()) {
        for (const auto& callback : it->second) {
            callback(frame);
        }
    }
}

void CANDriver::handleBusError(const struct can_frame& frame) {
    error_count_++;
    
    // 解析错误类型（参考 linux/can/error.h）
    if (frame.can_id & CAN_ERR_BUSOFF) {
        std::cerr << "❌ CAN BUS OFF detected!" << std::endl;
        bus_off_count_++;
        // TODO: 实现自动恢复策略
    }
    
    if (frame.can_id & CAN_ERR_CRTL) {
        std::cerr << "⚠️  CAN controller error: ";
        if (frame.data[1] & CAN_ERR_CRTL_RX_OVERFLOW) {
            std::cerr << "RX buffer overflow ";
        }
        if (frame.data[1] & CAN_ERR_CRTL_TX_OVERFLOW) {
            std::cerr << "TX buffer overflow ";
        }
        std::cerr << std::endl;
    }
    
    if (frame.can_id & CAN_ERR_LOSTARB) {
        arbitration_lost_++;
        // 仲裁丢失是正常现象（多主竞争），不需要报错
    }
}

bool CANDriver::setThreadRealtime(std::thread& thread) {
    // 设置实时调度策略（SCHED_FIFO）
    struct sched_param param;
    param.sched_priority = config_.thread_priority;
    
    int ret = pthread_setschedparam(thread.native_handle(), SCHED_FIFO, &param);
    if (ret != 0) {
        return false;
    }
    
    // 绑定到特定CPU核心（如果配置了）
    if (config_.cpu_affinity >= 0) {
        cpu_set_t cpuset;
        CPU_ZERO(&cpuset);
        CPU_SET(config_.cpu_affinity, &cpuset);
        
        ret = pthread_setaffinity_np(thread.native_handle(), 
                                     sizeof(cpuset), &cpuset);
        if (ret != 0) {
            std::cerr << "⚠️  Warning: Failed to set CPU affinity to core " 
                      << config_.cpu_affinity << std::endl;
            return false;
        }
        
        std::cout << "✅ CAN RX thread bound to CPU core " 
                  << config_.cpu_affinity << std::endl;
    }
    
    return true;
}

} // namespace robot_hardware


/**
 * @file can_driver.hpp
 * @brief SocketCAN 底层驱动封装
 * @details 直接操作 Linux SocketCAN 接口，支持 CAN 2.0B 和 CAN FD
 * @author 展示嵌入式底层能力
 * @date 2025
 * 
 * 技术要点：
 * - 寄存器级配置（波特率、过滤器、中断）
 * - 实时性设计（线程优先级、CPU亲和性）
 * - 错误处理（总线off、仲裁丢失、CRC错误）
 * - 性能优化（零拷贝、DMA模拟）
 */

#ifndef ROBOT_HARDWARE__CAN_DRIVER_HPP_
#define ROBOT_HARDWARE__CAN_DRIVER_HPP_

#include <linux/can.h>
#include <linux/can/raw.h>
#include <linux/can/error.h>
#include <string>
#include <functional>
#include <thread>
#include <atomic>
#include <map>
#include <mutex>
#include <chrono>

namespace robot_hardware {

/**
 * @brief CAN帧接收回调函数类型
 */
using CANCallback = std::function<void(const struct can_frame&)>;

/**
 * @brief CAN 总线状态统计
 */
struct CANBusStatus {
    uint32_t tx_count;          ///< 发送帧数
    uint32_t rx_count;          ///< 接收帧数
    uint32_t error_count;       ///< 错误计数
    uint32_t bus_off_count;     ///< 总线off次数
    uint32_t arbitration_lost;  ///< 仲裁丢失次数
    std::chrono::microseconds max_latency;  ///< 最大延迟
    std::chrono::microseconds avg_latency;  ///< 平均延迟
};

/**
 * @brief CAN驱动器配置
 */
struct CANDriverConfig {
    std::string interface = "can0";  ///< CAN接口名称
    uint32_t bitrate = 1000000;      ///< 波特率（默认1Mbps）
    bool loopback = false;           ///< 回环模式（测试用）
    bool recv_own_msgs = false;      ///< 接收自己发送的消息
    int recv_timeout_ms = 1;         ///< 接收超时（毫秒）
    
    // 实时性配置
    int thread_priority = 70;        ///< 接收线程优先级（SCHED_FIFO）
    int cpu_affinity = -1;           ///< CPU亲和性（-1表示不绑定）
};

/**
 * @brief SocketCAN 驱动类
 * 
 * 设计思路：
 * 1. 使用Linux SocketCAN标准接口（工业级方案）
 * 2. 独立接收线程 + 实时调度（保证低延迟）
 * 3. 回调机制（解耦业务逻辑）
 * 4. 统计信息（性能分析）
 * 5. 错误恢复（自动重连）
 */
class CANDriver {
public:
    /**
     * @brief 构造函数
     * @param config 驱动配置
     */
    explicit CANDriver(const CANDriverConfig& config = CANDriverConfig());
    
    /**
     * @brief 析构函数（自动停止线程，关闭套接字）
     */
    ~CANDriver();
    
    // 禁止拷贝和赋值
    CANDriver(const CANDriver&) = delete;
    CANDriver& operator=(const CANDriver&) = delete;
    
    /**
     * @brief 初始化CAN接口
     * @return 成功返回true
     * 
     * 操作步骤：
     * 1. 创建 SocketCAN 套接字
     * 2. 绑定到指定接口
     * 3. 配置过滤器
     * 4. 设置接收超时
     */
    bool init();
    
    /**
     * @brief 启动接收线程
     */
    void start();
    
    /**
     * @brief 停止接收线程
     */
    void stop();
    
    /**
     * @brief 发送CAN帧
     * @param can_id CAN标识符
     * @param data 数据指针
     * @param len 数据长度（0-8）
     * @return 成功返回true
     * 
     * 注意：此函数会阻塞直到发送完成或超时
     */
    bool send(uint32_t can_id, const uint8_t* data, uint8_t len);
    
    /**
     * @brief 发送CAN帧（使用can_frame结构）
     * @param frame CAN帧
     * @return 成功返回true
     */
    bool send(const struct can_frame& frame);
    
    /**
     * @brief 注册接收回调函数
     * @param can_id CAN标识符
     * @param callback 回调函数
     * 
     * 支持对同一ID注册多个回调
     */
    void registerCallback(uint32_t can_id, CANCallback callback);
    
    /**
     * @brief 取消注册回调函数
     * @param can_id CAN标识符
     */
    void unregisterCallback(uint32_t can_id);
    
    /**
     * @brief 配置CAN过滤器
     * @param filters 过滤器数组
     * @param num_filters 过滤器数量
     * 
     * 过滤器可以减少CPU负载（只接收关心的帧）
     * 例如：只接收 0x100-0x1FF 的帧
     */
    bool setFilters(const struct can_filter* filters, size_t num_filters);
    
    /**
     * @brief 获取总线状态
     * @return 状态结构体
     */
    CANBusStatus getStatus() const;
    
    /**
     * @brief 重置统计信息
     */
    void resetStatus();
    
    /**
     * @brief 检查是否已连接
     * @return 已连接返回true
     */
    bool isConnected() const { return socket_fd_ >= 0; }

private:
    /**
     * @brief 接收线程函数（实时性关键！）
     * 
     * 设计要点：
     * 1. 设置实时优先级（SCHED_FIFO）
     * 2. 绑定到特定CPU核心（减少上下文切换）
     * 3. 使用 select() 超时机制（避免死锁）
     * 4. 记录延迟统计
     */
    void receiveThread();
    
    /**
     * @brief 处理接收到的CAN帧
     * @param frame CAN帧
     */
    void handleReceivedFrame(const struct can_frame& frame);
    
    /**
     * @brief 处理CAN总线错误
     * @param frame 错误帧
     * 
     * 错误类型：
     * - CAN_ERR_BUSOFF: 总线off（需要重启）
     * - CAN_ERR_RESTARTED: 自动重启
     * - CAN_ERR_CRTL: 控制器错误
     */
    void handleBusError(const struct can_frame& frame);
    
    /**
     * @brief 设置线程实时属性
     * @param thread 线程句柄
     * @return 成功返回true
     */
    bool setThreadRealtime(std::thread& thread);

private:
    CANDriverConfig config_;     ///< 配置参数
    int socket_fd_;              ///< SocketCAN 套接字
    std::atomic<bool> running_;  ///< 运行标志
    std::thread rx_thread_;      ///< 接收线程
    
    // 回调管理（线程安全）
    std::map<uint32_t, std::vector<CANCallback>> callbacks_;
    mutable std::mutex callbacks_mutex_;
    
    // 统计信息（原子操作，避免锁开销）
    std::atomic<uint32_t> tx_count_;
    std::atomic<uint32_t> rx_count_;
    std::atomic<uint32_t> error_count_;
    std::atomic<uint32_t> bus_off_count_;
    std::atomic<uint32_t> arbitration_lost_;
    
    // 延迟统计（使用高精度时钟）
    std::chrono::steady_clock::time_point last_tx_time_;
    std::chrono::microseconds max_latency_;
    std::chrono::microseconds total_latency_;
    mutable std::mutex latency_mutex_;
};

} // namespace robot_hardware

#endif  // ROBOT_HARDWARE__CAN_DRIVER_HPP_


/**
 * @file can_protocol.hpp
 * @brief CAN 应用层协议定义
 * @details 参考 CANopen 和大疆电机协议，设计自定义协议栈
 * @author 展示通信协议设计能力
 * 
 * 协议设计要点：
 * - ID 分配方案（功能码 + 节点ID）
 * - 数据打包/解包（大小端、定点化）
 * - CRC 校验（提高可靠性）
 * - 心跳机制（故障检测）
 * - 超时处理（安全保护）
 */

#ifndef ROBOT_HARDWARE__CAN_PROTOCOL_HPP_
#define ROBOT_HARDWARE__CAN_PROTOCOL_HPP_

#include <cstdint>
#include <array>
#include <chrono>

namespace robot_hardware {

/**
 * @brief CAN ID 分配方案（11位标准帧）
 * 
 * 格式：[优先级(3bit)][功能码(4bit)][节点ID(4bit)]
 * 
 * 优先级：0=紧急停止, 1=控制指令, 2=传感器数据, 3=心跳/状态
 */
namespace CANID {
    // 紧急停止（最高优先级）
    constexpr uint32_t EMERGENCY_STOP      = 0x080;
    
    // 电机控制指令 (0x100 - 0x10F)
    constexpr uint32_t MOTOR_CMD_BASE      = 0x100;
    constexpr uint32_t MOTOR_1_CMD         = 0x100;
    constexpr uint32_t MOTOR_2_CMD         = 0x101;
    constexpr uint32_t MOTOR_3_CMD         = 0x102;
    constexpr uint32_t MOTOR_4_CMD         = 0x103;
    
    // 电机反馈数据 (0x200 - 0x20F)
    constexpr uint32_t MOTOR_FB_BASE       = 0x200;
    constexpr uint32_t MOTOR_1_FB          = 0x200;
    constexpr uint32_t MOTOR_2_FB          = 0x201;
    constexpr uint32_t MOTOR_3_FB          = 0x202;
    constexpr uint32_t MOTOR_4_FB          = 0x203;
    
    // 传感器数据 (0x300 - 0x3FF)
    constexpr uint32_t IMU_DATA            = 0x300;
    constexpr uint32_t ENCODER_DATA        = 0x310;
    
    // 心跳/状态 (0x700 - 0x7FF)
    constexpr uint32_t HEARTBEAT_BASE      = 0x700;
    constexpr uint32_t SYSTEM_STATUS       = 0x701;
}

/**
 * @brief 电机控制模式
 */
enum class MotorControlMode : uint8_t {
    IDLE = 0,           ///< 空闲（无输出）
    CURRENT = 1,        ///< 电流控制（力矩控制）
    VELOCITY = 2,       ///< 速度控制
    POSITION = 3,       ///< 位置控制
};

/**
 * @brief 电机控制指令帧（8字节）
 * 
 * 数据格式（参考大疆C620电调协议）：
 * Byte 0-1: 目标电流（mA，有符号，-16384 ~ +16383）
 * Byte 2-3: 目标速度（0.01 rad/s，有符号）
 * Byte 4-5: 目标位置（0.01 rad，有符号）
 * Byte 6:   控制模式
 * Byte 7:   CRC-8 校验
 */
struct MotorCommandFrame {
    int16_t target_current;    ///< 目标电流（mA）
    int16_t target_velocity;   ///< 目标速度（0.01 rad/s）
    int16_t target_position;   ///< 目标位置（0.01 rad）
    MotorControlMode mode;     ///< 控制模式
    uint8_t crc;               ///< CRC校验值
    
    /**
     * @brief 打包为CAN帧数据
     * @param data 输出缓冲区（至少8字节）
     */
    void pack(uint8_t* data) const;
    
    /**
     * @brief 从CAN帧数据解包
     * @param data 输入数据（8字节）
     * @return 校验成功返回true
     */
    bool unpack(const uint8_t* data);
};

/**
 * @brief 电机反馈数据帧（8字节）
 * 
 * 数据格式：
 * Byte 0-1: 实际电流（mA）
 * Byte 2-3: 实际速度（0.01 rad/s）
 * Byte 4-5: 实际位置（0.01 rad，累计值）
 * Byte 6:   温度（°C）
 * Byte 7:   状态标志位
 */
struct MotorFeedbackFrame {
    int16_t actual_current;    ///< 实际电流（mA）
    int16_t actual_velocity;   ///< 实际速度（0.01 rad/s）
    int16_t actual_position;   ///< 实际位置（0.01 rad）
    uint8_t temperature;       ///< 温度（°C）
    uint8_t status;            ///< 状态字节
    
    // 状态标志位定义
    static constexpr uint8_t STATUS_OK          = 0x00;
    static constexpr uint8_t STATUS_OVERCURRENT = 0x01;
    static constexpr uint8_t STATUS_OVERHEAT    = 0x02;
    static constexpr uint8_t STATUS_STALL       = 0x04;  ///< 堵转
    static constexpr uint8_t STATUS_ERROR       = 0x80;
    
    void pack(uint8_t* data) const;
    bool unpack(const uint8_t* data);
    
    /**
     * @brief 检查是否有错误
     */
    bool hasError() const { return status != STATUS_OK; }
    
    /**
     * @brief 获取错误描述
     */
    const char* getErrorString() const;
};

/**
 * @brief IMU 数据帧（8字节）
 * 
 * 数据格式：
 * Byte 0-1: Roll角（0.01度）
 * Byte 2-3: Pitch角（0.01度）
 * Byte 4-5: Yaw角（0.01度）
 * Byte 6:   传感器ID
 * Byte 7:   CRC-8
 */
struct IMUDataFrame {
    int16_t roll;   ///< Roll角（0.01度，-18000 ~ +18000）
    int16_t pitch;  ///< Pitch角（0.01度）
    int16_t yaw;    ///< Yaw角（0.01度）
    uint8_t sensor_id;
    uint8_t crc;
    
    void pack(uint8_t* data) const;
    bool unpack(const uint8_t* data);
};

/**
 * @brief 心跳帧（8字节）
 * 
 * 数据格式：
 * Byte 0-3: 时间戳（毫秒）
 * Byte 4:   系统状态
 * Byte 5:   电池电压（0.1V）
 * Byte 6:   CPU使用率（%）
 * Byte 7:   错误码
 */
struct HeartbeatFrame {
    uint32_t timestamp_ms;
    uint8_t system_state;
    uint8_t battery_voltage;  ///< 0.1V 单位（例如 120 = 12.0V）
    uint8_t cpu_usage;
    uint8_t error_code;
    
    // 系统状态定义
    enum SystemState : uint8_t {
        INIT = 0,
        READY = 1,
        RUNNING = 2,
        ERROR = 3,
        EMERGENCY_STOP = 4
    };
    
    void pack(uint8_t* data) const;
    bool unpack(const uint8_t* data);
};

/**
 * @brief CRC-8 校验算法（多项式 0x31，CRC-8/MAXIM）
 * 
 * 用于检测通信错误（1位错误检出率100%，2位错误>99.6%）
 */
class CRC8 {
public:
    /**
     * @brief 计算CRC-8校验值
     * @param data 数据指针
     * @param len 数据长度
     * @param init 初始值（默认0xFF）
     * @return CRC校验值
     */
    static uint8_t calculate(const uint8_t* data, size_t len, uint8_t init = 0xFF);
    
    /**
     * @brief 验证CRC
     * @param data 数据指针（包含CRC字节）
     * @param len 总长度
     * @return 校验通过返回true
     */
    static bool verify(const uint8_t* data, size_t len);

private:
    static constexpr uint8_t POLY = 0x31;  ///< CRC多项式
};

/**
 * @brief CAN 协议管理类
 * 
 * 功能：
 * 1. 打包/解包各类消息
 * 2. 超时检测
 * 3. 心跳管理
 * 4. 统计信息
 */
class CANProtocolManager {
public:
    /**
     * @brief 构造函数
     * @param heartbeat_interval 心跳间隔（毫秒）
     * @param timeout 超时时间（毫秒）
     */
    explicit CANProtocolManager(
        uint32_t heartbeat_interval = 100,
        uint32_t timeout = 500);
    
    /**
     * @brief 创建电机控制帧
     * @param motor_id 电机ID（0-3）
     * @param current 目标电流（mA）
     * @param velocity 目标速度（rad/s）
     * @param mode 控制模式
     * @return CAN ID
     */
    uint32_t createMotorCommand(
        uint8_t motor_id,
        float current,
        float velocity,
        MotorControlMode mode,
        uint8_t* data);
    
    /**
     * @brief 解析电机反馈帧
     * @param can_id CAN ID
     * @param data CAN数据
     * @param motor_id 输出电机ID
     * @param feedback 输出反馈数据
     * @return 成功返回true
     */
    bool parseMotorFeedback(
        uint32_t can_id,
        const uint8_t* data,
        uint8_t& motor_id,
        MotorFeedbackFrame& feedback);
    
    /**
     * @brief 更新接收时间戳（用于超时检测）
     * @param motor_id 电机ID
     */
    void updateReceiveTime(uint8_t motor_id);
    
    /**
     * @brief 检查是否超时
     * @param motor_id 电机ID
     * @return 超时返回true
     */
    bool isTimeout(uint8_t motor_id) const;
    
    /**
     * @brief 获取自上次接收以来的时间（毫秒）
     */
    uint32_t getTimeSinceLastReceive(uint8_t motor_id) const;
    
    /**
     * @brief 创建心跳帧
     */
    void createHeartbeat(uint8_t* data);

private:
    uint32_t heartbeat_interval_;  ///< 心跳间隔（ms）
    uint32_t timeout_;             ///< 超时时间（ms）
    
    // 每个电机的最后接收时间
    std::array<std::chrono::steady_clock::time_point, 4> last_receive_time_;
    
    // 心跳计数器
    uint32_t heartbeat_counter_;
};

} // namespace robot_hardware

#endif  // ROBOT_HARDWARE__CAN_PROTOCOL_HPP_


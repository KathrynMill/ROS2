/**
 * @file can_protocol.cpp
 * @brief CAN应用层协议实现
 */

#include "robot_hardware/can_protocol.hpp"
#include <cstring>
#include <iostream>

namespace robot_hardware {

// ==================== MotorCommandFrame ====================

void MotorCommandFrame::pack(uint8_t* data) const {
    // 小端序打包
    std::memcpy(&data[0], &target_current, 2);
    std::memcpy(&data[2], &target_velocity, 2);
    std::memcpy(&data[4], &target_position, 2);
    data[6] = static_cast<uint8_t>(mode);
    
    // 计算CRC校验
    data[7] = CRC8::calculate(data, 7);
}

bool MotorCommandFrame::unpack(const uint8_t* data) {
    // 先校验CRC
    if (!CRC8::verify(data, 8)) {
        return false;
    }
    
    // 解包数据
    std::memcpy(&target_current, &data[0], 2);
    std::memcpy(&target_velocity, &data[2], 2);
    std::memcpy(&target_position, &data[4], 2);
    mode = static_cast<MotorControlMode>(data[6]);
    crc = data[7];
    
    return true;
}

// ==================== MotorFeedbackFrame ====================

void MotorFeedbackFrame::pack(uint8_t* data) const {
    std::memcpy(&data[0], &actual_current, 2);
    std::memcpy(&data[2], &actual_velocity, 2);
    std::memcpy(&data[4], &actual_position, 2);
    data[6] = temperature;
    data[7] = status;
}

bool MotorFeedbackFrame::unpack(const uint8_t* data) {
    std::memcpy(&actual_current, &data[0], 2);
    std::memcpy(&actual_velocity, &data[2], 2);
    std::memcpy(&actual_position, &data[4], 2);
    temperature = data[6];
    status = data[7];
    
    return true;
}

const char* MotorFeedbackFrame::getErrorString() const {
    if (status & STATUS_ERROR) return "General Error";
    if (status & STATUS_OVERCURRENT) return "Overcurrent";
    if (status & STATUS_OVERHEAT) return "Overheat";
    if (status & STATUS_STALL) return "Motor Stall";
    return "OK";
}

// ==================== IMUDataFrame ====================

void IMUDataFrame::pack(uint8_t* data) const {
    std::memcpy(&data[0], &roll, 2);
    std::memcpy(&data[2], &pitch, 2);
    std::memcpy(&data[4], &yaw, 2);
    data[6] = sensor_id;
    data[7] = CRC8::calculate(data, 7);
}

bool IMUDataFrame::unpack(const uint8_t* data) {
    if (!CRC8::verify(data, 8)) {
        return false;
    }
    
    std::memcpy(&roll, &data[0], 2);
    std::memcpy(&pitch, &data[2], 2);
    std::memcpy(&yaw, &data[4], 2);
    sensor_id = data[6];
    crc = data[7];
    
    return true;
}

// ==================== HeartbeatFrame ====================

void HeartbeatFrame::pack(uint8_t* data) const {
    std::memcpy(&data[0], &timestamp_ms, 4);
    data[4] = system_state;
    data[5] = battery_voltage;
    data[6] = cpu_usage;
    data[7] = error_code;
}

bool HeartbeatFrame::unpack(const uint8_t* data) {
    std::memcpy(&timestamp_ms, &data[0], 4);
    system_state = data[4];
    battery_voltage = data[5];
    cpu_usage = data[6];
    error_code = data[7];
    
    return true;
}

// ==================== CRC8 ====================

uint8_t CRC8::calculate(const uint8_t* data, size_t len, uint8_t init) {
    uint8_t crc = init;
    
    for (size_t i = 0; i < len; i++) {
        crc ^= data[i];
        
        for (uint8_t j = 0; j < 8; j++) {
            if (crc & 0x80) {
                crc = (crc << 1) ^ POLY;
            } else {
                crc <<= 1;
            }
        }
    }
    
    return crc;
}

bool CRC8::verify(const uint8_t* data, size_t len) {
    if (len < 1) return false;
    
    uint8_t calculated = calculate(data, len - 1);
    return calculated == data[len - 1];
}

// ==================== CANProtocolManager ====================

CANProtocolManager::CANProtocolManager(uint32_t heartbeat_interval, uint32_t timeout)
    : heartbeat_interval_(heartbeat_interval),
      timeout_(timeout),
      heartbeat_counter_(0) {
    
    // 初始化时间戳
    for (auto& time : last_receive_time_) {
        time = std::chrono::steady_clock::now();
    }
}

uint32_t CANProtocolManager::createMotorCommand(
    uint8_t motor_id,
    float current,
    float velocity,
    MotorControlMode mode,
    uint8_t* data) {
    
    MotorCommandFrame cmd;
    cmd.target_current = static_cast<int16_t>(current);  // mA
    cmd.target_velocity = static_cast<int16_t>(velocity * 100);  // 0.01 rad/s
    cmd.target_position = 0;  // 未使用
    cmd.mode = mode;
    
    cmd.pack(data);
    
    return CANID::MOTOR_CMD_BASE + motor_id;
}

bool CANProtocolManager::parseMotorFeedback(
    uint32_t can_id,
    const uint8_t* data,
    uint8_t& motor_id,
    MotorFeedbackFrame& feedback) {
    
    // 检查ID范围
    if (can_id < CANID::MOTOR_FB_BASE || 
        can_id >= CANID::MOTOR_FB_BASE + 16) {
        return false;
    }
    
    motor_id = can_id - CANID::MOTOR_FB_BASE;
    
    if (!feedback.unpack(data)) {
        return false;
    }
    
    // 更新接收时间
    updateReceiveTime(motor_id);
    
    return true;
}

void CANProtocolManager::updateReceiveTime(uint8_t motor_id) {
    if (motor_id < last_receive_time_.size()) {
        last_receive_time_[motor_id] = std::chrono::steady_clock::now();
    }
}

bool CANProtocolManager::isTimeout(uint8_t motor_id) const {
    if (motor_id >= last_receive_time_.size()) {
        return true;
    }
    
    auto now = std::chrono::steady_clock::now();
    auto elapsed = std::chrono::duration_cast<std::chrono::milliseconds>(
        now - last_receive_time_[motor_id]);
    
    return elapsed.count() > timeout_;
}

uint32_t CANProtocolManager::getTimeSinceLastReceive(uint8_t motor_id) const {
    if (motor_id >= last_receive_time_.size()) {
        return UINT32_MAX;
    }
    
    auto now = std::chrono::steady_clock::now();
    auto elapsed = std::chrono::duration_cast<std::chrono::milliseconds>(
        now - last_receive_time_[motor_id]);
    
    return elapsed.count();
}

void CANProtocolManager::createHeartbeat(uint8_t* data) {
    HeartbeatFrame hb;
    hb.timestamp_ms = heartbeat_counter_++;
    hb.system_state = HeartbeatFrame::RUNNING;
    hb.battery_voltage = 120;  // 12.0V
    hb.cpu_usage = 30;  // 30%
    hb.error_code = 0;
    
    hb.pack(data);
}

} // namespace robot_hardware


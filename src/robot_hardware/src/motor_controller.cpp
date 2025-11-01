/**
 * @file motor_controller.cpp
 * @brief 电机控制器实现
 */

#include "robot_hardware/can_protocol.hpp"
#include "robot_control/pid_controller.hpp"
#include <memory>

namespace robot_hardware {

/**
 * @brief 单个电机控制器
 */
class MotorController {
public:
    explicit MotorController(uint8_t motor_id) 
        : motor_id_(motor_id) {
        
        // 配置PID参数（速度环）
        robot_control::PIDConfig pid_config;
        pid_config.kp = 0.5f;
        pid_config.ki = 0.1f;
        pid_config.kd = 0.01f;
        pid_config.output_limit = 10000.0f;  // 最大电流10A
        pid_config.integral_limit = 5000.0f;
        pid_config.derivative_filter_coef = 0.1f;
        
        pid_ = std::make_unique<robot_control::PIDController>(pid_config);
    }
    
    /**
     * @brief 更新控制器
     * @param target_velocity 目标速度（rad/s）
     * @param actual_velocity 实际速度（rad/s）
     * @param dt 时间步长（秒）
     * @return 控制电流（mA）
     */
    float update(float target_velocity, float actual_velocity, float dt) {
        return pid_->update(target_velocity, actual_velocity, dt);
    }
    
    void reset() {
        pid_->reset();
    }
    
    uint8_t getMotorId() const { return motor_id_; }

private:
    uint8_t motor_id_;
    std::unique_ptr<robot_control::PIDController> pid_;
};

} // namespace robot_hardware


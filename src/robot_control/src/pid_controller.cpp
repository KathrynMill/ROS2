/**
 * @file pid_controller.cpp
 * @brief 增强型PID控制器实现
 */

#include "robot_control/pid_controller.hpp"
#include <cmath>
#include <algorithm>

namespace robot_control {

PIDController::PIDController(const PIDConfig& config)
    : config_(config),
      error_(0.0f),
      prev_error_(0.0f),
      integral_(0.0f),
      derivative_(0.0f),
      derivative_filtered_(0.0f),
      prev_setpoint_(0.0f),
      enabled_(true),
      first_call_(true) {
}

float PIDController::update(float setpoint, float measured, float dt) {
    if (!enabled_ || dt <= 0.0f) {
        return 0.0f;
    }
    
    // 计算误差
    error_ = setpoint - measured;
    
    // 首次调用初始化
    if (first_call_) {
        prev_error_ = error_;
        prev_setpoint_ = setpoint;
        first_call_ = false;
    }
    
    // 1. 比例项
    float p_term = config_.kp * error_;
    
    // 2. 积分项（抗饱和处理）
    integral_ += error_ * dt;
    
    // 积分限幅
    integral_ = clamp(integral_, -config_.integral_limit, config_.integral_limit);
    
    float i_term = config_.ki * integral_;
    
    // 3. 微分项（带滤波）
    derivative_ = (error_ - prev_error_) / dt;
    
    // 一阶低通滤波器（抑制噪声）
    derivative_filtered_ = config_.derivative_filter_coef * derivative_ +
                          (1.0f - config_.derivative_filter_coef) * derivative_filtered_;
    
    float d_term = config_.kd * derivative_filtered_;
    
    // 4. 前馈项
    float feedforward = 0.0f;
    if (config_.kf > 0.0f) {
        float setpoint_derivative = (setpoint - prev_setpoint_) / dt;
        feedforward = config_.kf * setpoint_derivative;
    }
    
    // 5. 总输出
    float output = p_term + i_term + d_term + feedforward;
    
    // 6. 输出限幅
    output = clamp(output, -config_.output_limit, config_.output_limit);
    
    // 7. 死区处理
    output = applyDeadzone(output);
    
    // 更新历史值
    prev_error_ = error_;
    prev_setpoint_ = setpoint;
    
    return output;
}

void PIDController::reset() {
    error_ = 0.0f;
    prev_error_ = 0.0f;
    integral_ = 0.0f;
    derivative_ = 0.0f;
    derivative_filtered_ = 0.0f;
    first_call_ = true;
}

bool PIDController::isAtSetpoint() const {
    return std::fabs(error_) < config_.setpoint_tolerance;
}

void PIDController::setGains(float kp, float ki, float kd) {
    config_.kp = kp;
    config_.ki = ki;
    config_.kd = kd;
}

void PIDController::setOutputLimits(float min, float max) {
    config_.output_limit = std::max(std::fabs(min), std::fabs(max));
}

void PIDController::setIntegralLimit(float limit) {
    config_.integral_limit = std::fabs(limit);
}

float PIDController::clamp(float value, float min, float max) const {
    if (value < min) return min;
    if (value > max) return max;
    return value;
}

float PIDController::applyDeadzone(float value) const {
    if (std::fabs(value) < config_.deadzone) {
        return 0.0f;
    }
    return value;
}

// ==================== CascadePIDController ====================

CascadePIDController::CascadePIDController(
    const PIDConfig& outer_config,
    const PIDConfig& inner_config)
    : outer_pid_(outer_config),
      inner_pid_(inner_config) {
}

float CascadePIDController::update(
    float position_setpoint,
    float position_measured,
    float velocity_measured,
    float dt) {
    
    // 外环：位置控制 -> 输出速度目标
    float velocity_setpoint = outer_pid_.update(position_setpoint, position_measured, dt);
    
    // 内环：速度控制 -> 输出电流/PWM
    float output = inner_pid_.update(velocity_setpoint, velocity_measured, dt);
    
    return output;
}

void CascadePIDController::reset() {
    outer_pid_.reset();
    inner_pid_.reset();
}

} // namespace robot_control


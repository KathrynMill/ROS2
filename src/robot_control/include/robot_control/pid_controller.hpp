/**
 * @file pid_controller.hpp
 * @brief 增强型 PID 控制器
 * @details 不是简单的PID，而是工业级实现
 * @author 展示控制算法能力
 * 
 * 技术亮点：
 * - 抗积分饱和（积分限幅 + 条件积分）
 * - 微分滤波（抑制测量噪声）
 * - 前馈补偿（提高响应速度）
 * - 死区处理（避免振荡）
 * - 参数自适应（简单版）
 */

#ifndef ROBOT_CONTROL__PID_CONTROLLER_HPP_
#define ROBOT_CONTROL__PID_CONTROLLER_HPP_

#include <cstdint>
#include <limits>
#include <memory>

namespace robot_control {

/**
 * @brief PID 控制器参数
 */
struct PIDConfig {
    // PID 三个基本参数
    float kp = 1.0f;        ///< 比例增益
    float ki = 0.0f;        ///< 积分增益
    float kd = 0.0f;        ///< 微分增益
    
    // 抗饱和参数
    float integral_limit = std::numeric_limits<float>::max();  ///< 积分限幅
    float output_limit = std::numeric_limits<float>::max();    ///< 输出限幅
    
    // 微分滤波器参数（一阶低通滤波）
    float derivative_filter_coef = 0.1f;  ///< 滤波系数（0-1，越小越平滑）
    
    // 死区参数（小于此值输出为0，避免抖动）
    float deadzone = 0.0f;
    
    // 前馈增益（feedforward）
    float kf = 0.0f;        ///< 前馈增益
    
    // 其他
    float setpoint_tolerance = 0.01f;  ///< 到达目标判定阈值
};

/**
 * @brief 增强型 PID 控制器
 * 
 * 控制方程（增量式）：
 *   u(k) = Kp * e(k) + Ki * Σe(k) + Kd * (e(k) - e(k-1)) + Kf * setpoint'(k)
 * 
 * 特点：
 * 1. 抗积分饱和：积分分离 + 积分限幅
 * 2. 微分滤波：抑制高频噪声
 * 3. 前馈控制：提高响应速度
 * 4. 死区处理：避免静态误差引起的振荡
 */
class PIDController {
public:
    /**
     * @brief 构造函数
     * @param config PID参数配置
     */
    explicit PIDController(const PIDConfig& config = PIDConfig());
    
    /**
     * @brief 计算控制输出
     * @param setpoint 目标值
     * @param measured 测量值
     * @param dt 时间步长（秒）
     * @return 控制输出
     * 
     * 典型调用频率：1kHz（1ms周期）
     */
    float update(float setpoint, float measured, float dt);
    
    /**
     * @brief 重置控制器状态
     */
    void reset();
    
    /**
     * @brief 检查是否已到达目标
     * @return 误差小于容差返回true
     */
    bool isAtSetpoint() const;
    
    /**
     * @brief 获取当前误差
     */
    float getError() const { return error_; }
    
    /**
     * @brief 获取积分项（调试用）
     */
    float getIntegral() const { return integral_; }
    
    /**
     * @brief 获取微分项（调试用）
     */
    float getDerivative() const { return derivative_filtered_; }
    
    /**
     * @brief 设置 PID 参数
     */
    void setGains(float kp, float ki, float kd);
    
    /**
     * @brief 设置输出限幅
     */
    void setOutputLimits(float min, float max);
    
    /**
     * @brief 设置积分限幅
     */
    void setIntegralLimit(float limit);
    
    /**
     * @brief 启用/禁用控制器
     */
    void setEnabled(bool enabled) { enabled_ = enabled; }
    bool isEnabled() const { return enabled_; }

private:
    /**
     * @brief 限幅函数
     */
    float clamp(float value, float min, float max) const;
    
    /**
     * @brief 应用死区
     */
    float applyDeadzone(float value) const;

private:
    PIDConfig config_;      ///< 配置参数
    
    // 控制器状态变量
    float error_;           ///< 当前误差
    float prev_error_;      ///< 上一次误差
    float integral_;        ///< 积分累加值
    float derivative_;      ///< 微分值（原始）
    float derivative_filtered_;  ///< 微分值（滤波后）
    
    float prev_setpoint_;   ///< 上一次目标值（用于前馈）
    
    bool enabled_;          ///< 使能标志
    bool first_call_;       ///< 首次调用标志
};

/**
 * @brief 串级 PID 控制器（位置-速度串级）
 * 
 * 应用场景：位置控制
 * 
 * 架构：
 *   外环（位置）：慢速，输出为速度目标
 *   内环（速度）：快速，输出为电流/PWM
 * 
 * 优点：
 *   - 响应更快
 *   - 超调更小
 *   - 抗干扰能力强
 */
class CascadePIDController {
public:
    /**
     * @brief 构造函数
     * @param outer_config 外环PID参数（位置）
     * @param inner_config 内环PID参数（速度）
     */
    CascadePIDController(
        const PIDConfig& outer_config,
        const PIDConfig& inner_config);
    
    /**
     * @brief 更新控制器
     * @param position_setpoint 目标位置
     * @param position_measured 测量位置
     * @param velocity_measured 测量速度
     * @param dt 时间步长
     * @return 控制输出（电流/PWM）
     */
    float update(
        float position_setpoint,
        float position_measured,
        float velocity_measured,
        float dt);
    
    /**
     * @brief 重置
     */
    void reset();
    
    /**
     * @brief 获取外环PID（用于调参）
     */
    PIDController& getOuterPID() { return outer_pid_; }
    
    /**
     * @brief 获取内环PID（用于调参）
     */
    PIDController& getInnerPID() { return inner_pid_; }

private:
    PIDController outer_pid_;  ///< 外环（位置控制）
    PIDController inner_pid_;  ///< 内环（速度控制）
};

} // namespace robot_control

#endif  // ROBOT_CONTROL__PID_CONTROLLER_HPP_


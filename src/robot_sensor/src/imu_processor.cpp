/**
 * @file imu_processor.cpp
 * @brief IMU数据处理实现
 */

#include "robot_sensor/imu_processor.hpp"
#include <cmath>

namespace robot_sensor {

// ==================== KalmanFilter1D ====================

KalmanFilter1D::KalmanFilter1D(float process_noise, float measurement_noise)
    : state_(0.0f),
      velocity_(0.0f),
      process_noise_(process_noise),
      measurement_noise_(measurement_noise) {
    
    // 初始化协方差矩阵
    P_[0][0] = 1.0f;
    P_[0][1] = 0.0f;
    P_[1][0] = 0.0f;
    P_[1][1] = 1.0f;
}

float KalmanFilter1D::update(float measurement, float dt) {
    // 预测步骤
    float F[2][2] = {{1.0f, dt}, {0.0f, 1.0f}};  // 状态转移矩阵
    
    // 状态预测
    float state_pred = state_ + velocity_ * dt;
    float velocity_pred = velocity_;
    
    // 协方差预测 P = F*P*F' + Q
    float P00 = P_[0][0] + dt * (P_[1][0] + P_[0][1]) + dt * dt * P_[1][1] + process_noise_;
    float P01 = P_[0][1] + dt * P_[1][1];
    float P10 = P_[1][0] + dt * P_[1][1];
    float P11 = P_[1][1] + process_noise_;
    
    // 更新步骤
    float S = P00 + measurement_noise_;  // 创新协方差
    float K[2] = {P00 / S, P10 / S};  // 卡尔曼增益
    
    float innovation = measurement - state_pred;  // 创新
    
    // 状态更新
    state_ = state_pred + K[0] * innovation;
    velocity_ = velocity_pred + K[1] * innovation;
    
    // 协方差更新
    P_[0][0] = (1.0f - K[0]) * P00;
    P_[0][1] = (1.0f - K[0]) * P01;
    P_[1][0] = P10 - K[1] * P00;
    P_[1][1] = P11 - K[1] * P01;
    
    return state_;
}

void KalmanFilter1D::reset() {
    state_ = 0.0f;
    velocity_ = 0.0f;
    P_[0][0] = 1.0f;
    P_[0][1] = 0.0f;
    P_[1][0] = 0.0f;
    P_[1][1] = 1.0f;
}

// ==================== IMUProcessor ====================

IMUProcessor::IMUProcessor()
    : roll_(0.0f),
      pitch_(0.0f),
      yaw_(0.0f),
      roll_filter_(0.001f, 0.01f),   // 过程噪声, 测量噪声
      pitch_filter_(0.001f, 0.01f) {
}

void IMUProcessor::update(
    float accel_x, float accel_y, float accel_z,
    float gyro_x, float gyro_y, float gyro_z,
    float dt) {
    
    // 1. 从加速度计计算倾斜角（测量值）
    float roll_accel = std::atan2(accel_y, accel_z);
    float pitch_accel = std::atan2(-accel_x, 
                                    std::sqrt(accel_y*accel_y + accel_z*accel_z));
    
    // 2. 卡尔曼滤波融合加速度计和陀螺仪
    roll_ = roll_filter_.update(roll_accel, dt);
    pitch_ = pitch_filter_.update(pitch_accel, dt);
    
    // 3. Yaw角积分（陀螺仪）
    yaw_ += gyro_z * dt;
    
    // 归一化到 [-pi, pi]
    while (yaw_ > M_PI) yaw_ -= 2.0f * M_PI;
    while (yaw_ < -M_PI) yaw_ += 2.0f * M_PI;
}

} // namespace robot_sensor


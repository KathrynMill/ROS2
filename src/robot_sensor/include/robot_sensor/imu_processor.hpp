/**
 * @file imu_processor.hpp
 * @brief IMU数据处理（卡尔曼滤波）
 */

#ifndef ROBOT_SENSOR__IMU_PROCESSOR_HPP_
#define ROBOT_SENSOR__IMU_PROCESSOR_HPP_

#include <array>

namespace robot_sensor {

/**
 * @brief 简化的卡尔曼滤波器（用于IMU姿态估计）
 */
class KalmanFilter1D {
public:
    KalmanFilter1D(float process_noise, float measurement_noise);
    
    float update(float measurement, float dt);
    void reset();
    
    float getState() const { return state_; }
    float getVelocity() const { return velocity_; }

private:
    float state_;           // 状态（角度）
    float velocity_;        // 速度
    float process_noise_;   // 过程噪声
    float measurement_noise_; // 测量噪声
    std::array<std::array<float, 2>, 2> P_;  // 协方差矩阵
};

/**
 * @brief IMU数据处理器
 */
class IMUProcessor {
public:
    IMUProcessor();
    
    /**
     * @brief 更新滤波器
     * @param accel_x, accel_y, accel_z 加速度（m/s²）
     * @param gyro_x, gyro_y, gyro_z 角速度（rad/s）
     * @param dt 时间步长（秒）
     */
    void update(float accel_x, float accel_y, float accel_z,
                float gyro_x, float gyro_y, float gyro_z,
                float dt);
    
    float getRoll() const { return roll_; }
    float getPitch() const { return pitch_; }
    float getYaw() const { return yaw_; }

private:
    float roll_;
    float pitch_;
    float yaw_;
    
    KalmanFilter1D roll_filter_;
    KalmanFilter1D pitch_filter_;
};

} // namespace robot_sensor

#endif  // ROBOT_SENSOR__IMU_PROCESSOR_HPP_


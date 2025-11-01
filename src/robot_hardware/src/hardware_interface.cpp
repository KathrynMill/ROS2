/**
 * @file hardware_interface.cpp
 * @brief ros2_control硬件接口实现
 */

#include "robot_hardware/hardware_interface.hpp"
#include <pluginlib/class_list_macros.hpp>

namespace robot_hardware {

hardware_interface::CallbackReturn RobotHardwareInterface::on_init(
    const hardware_interface::HardwareInfo& info) {
    
    if (hardware_interface::SystemInterface::on_init(info) != 
        hardware_interface::CallbackReturn::SUCCESS) {
        return hardware_interface::CallbackReturn::ERROR;
    }
    
    // 初始化状态向量
    hw_positions_.resize(info_.joints.size(), 0.0);
    hw_velocities_.resize(info_.joints.size(), 0.0);
    hw_efforts_.resize(info_.joints.size(), 0.0);
    hw_commands_velocity_.resize(info_.joints.size(), 0.0);
    
    RCLCPP_INFO(logger_, "Initialized hardware interface with %zu joints", 
                info_.joints.size());
    
    return hardware_interface::CallbackReturn::SUCCESS;
}

hardware_interface::CallbackReturn RobotHardwareInterface::on_configure(
    const rclcpp_lifecycle::State& /*previous_state*/) {
    
    // 读取CAN接口参数
    std::string can_interface = "vcan0";  // 默认虚拟CAN
    if (info_.hardware_parameters.find("can_interface") != info_.hardware_parameters.end()) {
        can_interface = info_.hardware_parameters["can_interface"];
    }
    
    // 初始化CAN驱动
    CANDriverConfig can_config;
    can_config.interface = can_interface;
    can_config.bitrate = 1000000;  // 1Mbps
    can_config.thread_priority = 70;
    can_config.cpu_affinity = 2;  // 绑定到CPU 2
    
    can_driver_ = std::make_unique<CANDriver>(can_config);
    
    if (!can_driver_->init()) {
        RCLCPP_ERROR(logger_, "Failed to initialize CAN driver on %s", 
                     can_interface.c_str());
        return hardware_interface::CallbackReturn::ERROR;
    }
    
    // 初始化协议管理器
    protocol_manager_ = std::make_unique<CANProtocolManager>();
    
    // 注册CAN接收回调
    for (size_t i = 0; i < hw_positions_.size(); ++i) {
        uint32_t feedback_id = CANID::MOTOR_FB_BASE + i;
        
        can_driver_->registerCallback(feedback_id, 
            [this, i](const struct can_frame& frame) {
                // 解析电机反馈
                uint8_t motor_id;
                MotorFeedbackFrame feedback;
                if (protocol_manager_->parseMotorFeedback(
                    frame.can_id, frame.data, motor_id, feedback)) {
                    
                    // 更新状态
                    hw_positions_[i] = feedback.actual_position * 0.01;  // 转为rad
                    hw_velocities_[i] = feedback.actual_velocity * 0.01;  // 转为rad/s
                    hw_efforts_[i] = feedback.actual_current * 0.001;  // 转为A
                }
            });
    }
    
    can_driver_->start();
    
    RCLCPP_INFO(logger_, "Hardware interface configured on %s", can_interface.c_str());
    
    return hardware_interface::CallbackReturn::SUCCESS;
}

hardware_interface::CallbackReturn RobotHardwareInterface::on_activate(
    const rclcpp_lifecycle::State& /*previous_state*/) {
    
    RCLCPP_INFO(logger_, "Hardware interface activated");
    return hardware_interface::CallbackReturn::SUCCESS;
}

hardware_interface::CallbackReturn RobotHardwareInterface::on_deactivate(
    const rclcpp_lifecycle::State& /*previous_state*/) {
    
    if (can_driver_) {
        can_driver_->stop();
    }
    
    RCLCPP_INFO(logger_, "Hardware interface deactivated");
    return hardware_interface::CallbackReturn::SUCCESS;
}

std::vector<hardware_interface::StateInterface> 
RobotHardwareInterface::export_state_interfaces() {
    
    std::vector<hardware_interface::StateInterface> state_interfaces;
    
    for (size_t i = 0; i < info_.joints.size(); ++i) {
        state_interfaces.emplace_back(
            hardware_interface::StateInterface(
                info_.joints[i].name,
                hardware_interface::HW_IF_POSITION,
                &hw_positions_[i]));
        
        state_interfaces.emplace_back(
            hardware_interface::StateInterface(
                info_.joints[i].name,
                hardware_interface::HW_IF_VELOCITY,
                &hw_velocities_[i]));
        
        state_interfaces.emplace_back(
            hardware_interface::StateInterface(
                info_.joints[i].name,
                hardware_interface::HW_IF_EFFORT,
                &hw_efforts_[i]));
    }
    
    return state_interfaces;
}

std::vector<hardware_interface::CommandInterface> 
RobotHardwareInterface::export_command_interfaces() {
    
    std::vector<hardware_interface::CommandInterface> command_interfaces;
    
    for (size_t i = 0; i < info_.joints.size(); ++i) {
        command_interfaces.emplace_back(
            hardware_interface::CommandInterface(
                info_.joints[i].name,
                hardware_interface::HW_IF_VELOCITY,
                &hw_commands_velocity_[i]));
    }
    
    return command_interfaces;
}

hardware_interface::return_type RobotHardwareInterface::read(
    const rclcpp::Time& /*time*/, const rclcpp::Duration& /*period*/) {
    
    // 数据在CAN回调中已更新
    // 这里只做超时检测
    for (size_t i = 0; i < hw_positions_.size(); ++i) {
        if (protocol_manager_->isTimeout(i)) {
            RCLCPP_WARN_THROTTLE(logger_, *rclcpp::Clock::make_shared(), 1000,
                               "Motor %zu timeout!", i);
        }
    }
    
    return hardware_interface::return_type::OK;
}

hardware_interface::return_type RobotHardwareInterface::write(
    const rclcpp::Time& /*time*/, const rclcpp::Duration& /*period*/) {
    
    // 发送电机控制指令
    for (size_t i = 0; i < hw_commands_velocity_.size(); ++i) {
        uint8_t data[8];
        float current = hw_commands_velocity_[i] * 1000.0;  // rad/s转为mA（简化）
        
        uint32_t can_id = protocol_manager_->createMotorCommand(
            i,
            current,
            hw_commands_velocity_[i],
            MotorControlMode::VELOCITY,
            data);
        
        can_driver_->send(can_id, data, 8);
    }
    
    return hardware_interface::return_type::OK;
}

} // namespace robot_hardware

// 导出插件
PLUGINLIB_EXPORT_CLASS(
    robot_hardware::RobotHardwareInterface,
    hardware_interface::SystemInterface)


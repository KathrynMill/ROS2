/**
 * @file hardware_interface.hpp
 * @brief ros2_control硬件接口定义
 */

#ifndef ROBOT_HARDWARE__HARDWARE_INTERFACE_HPP_
#define ROBOT_HARDWARE__HARDWARE_INTERFACE_HPP_

#include <hardware_interface/system_interface.hpp>
#include <hardware_interface/types/hardware_interface_type_values.hpp>
#include <rclcpp/rclcpp.hpp>
#include <rclcpp_lifecycle/state.hpp>
#include "can_driver.hpp"
#include "can_protocol.hpp"
#include <vector>
#include <memory>

namespace robot_hardware {

class RobotHardwareInterface : public hardware_interface::SystemInterface {
public:
    RCLCPP_SHARED_PTR_DEFINITIONS(RobotHardwareInterface)
    
    hardware_interface::CallbackReturn on_init(
        const hardware_interface::HardwareInfo& info) override;
    
    hardware_interface::CallbackReturn on_configure(
        const rclcpp_lifecycle::State& previous_state) override;
    
    hardware_interface::CallbackReturn on_activate(
        const rclcpp_lifecycle::State& previous_state) override;
    
    hardware_interface::CallbackReturn on_deactivate(
        const rclcpp_lifecycle::State& previous_state) override;
    
    std::vector<hardware_interface::StateInterface> export_state_interfaces() override;
    
    std::vector<hardware_interface::CommandInterface> export_command_interfaces() override;
    
    hardware_interface::return_type read(
        const rclcpp::Time& time, const rclcpp::Duration& period) override;
    
    hardware_interface::return_type write(
        const rclcpp::Time& time, const rclcpp::Duration& period) override;

private:
    std::unique_ptr<CANDriver> can_driver_;
    std::unique_ptr<CANProtocolManager> protocol_manager_;
    
    std::vector<double> hw_positions_;
    std::vector<double> hw_velocities_;
    std::vector<double> hw_efforts_;
    std::vector<double> hw_commands_velocity_;
    
    rclcpp::Logger logger_{rclcpp::get_logger("RobotHardwareInterface")};
};

} // namespace robot_hardware

#endif  // ROBOT_HARDWARE__HARDWARE_INTERFACE_HPP_


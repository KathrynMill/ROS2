#!/bin/bash
################################################################################
# 带密码的自动安装脚本
# 使用方法: echo "your_password" | ./install_with_password.sh
################################################################################

set -e

SUDO_PASS="123456"

# 函数：运行sudo命令
run_sudo() {
    echo "$SUDO_PASS" | sudo -S "$@"
}

export DEBIAN_FRONTEND=noninteractive

echo "=============================================="
echo "  ROS2 Humble 自动安装"
echo "=============================================="

# 更新系统
echo "[1/9] 更新系统..."
run_sudo apt update

# 安装基础工具
echo "[2/9] 安装基础工具..."
run_sudo apt install -y curl gnupg lsb-release software-properties-common \
    build-essential git wget

# 添加ROS2仓库
echo "[3/9] 添加ROS2仓库..."
run_sudo mkdir -p /usr/share/keyrings
run_sudo curl -sSL https://raw.githubusercontent.com/ros/rosdistro/master/ros.key \
    -o /usr/share/keyrings/ros-archive-keyring.gpg

echo "deb [arch=$(dpkg --print-architecture) signed-by=/usr/share/keyrings/ros-archive-keyring.gpg] \
http://packages.ros.org/ros2/ubuntu jammy main" | \
run_sudo tee /etc/apt/sources.list.d/ros2.list > /dev/null

run_sudo apt update

# 安装ROS2
echo "[4/9] 安装ROS2 Humble（约10-20分钟）..."
run_sudo apt install -y ros-humble-desktop

# 安装开发工具
echo "[5/9] 安装开发工具..."
run_sudo apt install -y python3-colcon-common-extensions python3-rosdep python3-vcstool python3-pip

# 初始化rosdep
echo "[6/9] 初始化rosdep..."
if [ ! -f /etc/ros/rosdep/sources.list.d/20-default.list ]; then
    run_sudo rosdep init || true
fi
rosdep update --include-eol-distros || true

# 安装项目依赖
echo "[7/9] 安装项目依赖..."
run_sudo apt install -y \
    ros-humble-gazebo-ros-pkgs \
    ros-humble-navigation2 \
    ros-humble-nav2-bringup \
    ros-humble-ros2-control \
    ros-humble-ros2-controllers \
    ros-humble-controller-manager \
    ros-humble-diff-drive-controller \
    ros-humble-joint-state-broadcaster \
    ros-humble-xacro \
    ros-humble-robot-state-publisher \
    ros-humble-joint-state-publisher \
    ros-humble-rmw-cyclonedds-cpp \
    gazebo \
    can-utils \
    tmux \
    obs-studio || echo "部分包可能安装失败，继续..."

# 配置环境变量
echo "[8/9] 配置环境..."
if ! grep -q "source /opt/ros/humble/setup.bash" ~/.bashrc; then
    echo "" >> ~/.bashrc
    echo "# ROS2 Humble" >> ~/.bashrc
    echo "source /opt/ros/humble/setup.bash" >> ~/.bashrc
    echo "export RMW_IMPLEMENTATION=rmw_cyclonedds_cpp" >> ~/.bashrc
fi

# 配置虚拟CAN
echo "[9/9] 配置虚拟CAN..."
run_sudo modprobe vcan || true
run_sudo ip link add dev vcan0 type vcan 2>/dev/null || true
run_sudo ip link set up vcan0 2>/dev/null || true

echo ""
echo "=============================================="
echo "  ✅ 安装完成！"
echo "=============================================="
echo ""
echo "执行以下命令加载环境："
echo "  source ~/.bashrc"
echo ""
echo "然后编译运行："
echo "  cd /home/aa/桌面/新建文件夹/ros2_rk3588_autonomous_robot"
echo "  colcon build --symlink-install"
echo "  source install/setup.bash"
echo "  ros2 launch robot_bringup robot_sim.launch.py"


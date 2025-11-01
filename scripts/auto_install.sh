#!/bin/bash
################################################################################
# 自动化安装脚本（无需交互）
################################################################################

set -e

export DEBIAN_FRONTEND=noninteractive

echo "=============================================="
echo "  ROS2 Humble 自动安装（Ubuntu 25.04）"
echo "=============================================="

# 更新系统
echo "[1/9] 更新系统..."
sudo apt update

# 安装基础工具
echo "[2/9] 安装基础工具..."
sudo apt install -y curl gnupg lsb-release software-properties-common \
    build-essential git wget

# 添加ROS2仓库
echo "[3/9] 添加ROS2仓库..."
sudo mkdir -p /usr/share/keyrings
sudo curl -sSL https://raw.githubusercontent.com/ros/rosdistro/master/ros.key \
    -o /usr/share/keyrings/ros-archive-keyring.gpg

# Ubuntu 25.04可能没有官方支持，尝试使用24.04的包
echo "deb [arch=$(dpkg --print-architecture) signed-by=/usr/share/keyrings/ros-archive-keyring.gpg] \
http://packages.ros.org/ros2/ubuntu noble main" | \
sudo tee /etc/apt/sources.list.d/ros2.list > /dev/null

sudo apt update

# 安装ROS2
echo "[4/9] 安装ROS2 Humble（这需要10-20分钟）..."
sudo apt install -y ros-humble-desktop || {
    echo "尝试使用jammy源（Ubuntu 22.04）..."
    echo "deb [arch=$(dpkg --print-architecture) signed-by=/usr/share/keyrings/ros-archive-keyring.gpg] \
    http://packages.ros.org/ros2/ubuntu jammy main" | \
    sudo tee /etc/apt/sources.list.d/ros2.list > /dev/null
    sudo apt update
    sudo apt install -y ros-humble-desktop
}

# 安装开发工具
echo "[5/9] 安装开发工具..."
sudo apt install -y python3-colcon-common-extensions python3-rosdep python3-vcstool

# 初始化rosdep
echo "[6/9] 初始化rosdep..."
if [ ! -f /etc/ros/rosdep/sources.list.d/20-default.list ]; then
    sudo rosdep init || true
fi
rosdep update --include-eol-distros || true

# 安装项目依赖
echo "[7/9] 安装项目依赖..."
sudo apt install -y \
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
    tmux || echo "部分包安装失败，继续..."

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
sudo modprobe vcan || true
sudo ip link add dev vcan0 type vcan 2>/dev/null || true
sudo ip link set up vcan0 2>/dev/null || true

echo ""
echo "=============================================="
echo "  ✅ 安装完成！"
echo "=============================================="
echo ""
echo "下一步："
echo "  source ~/.bashrc"
echo "  ./scripts/build_and_run.sh"


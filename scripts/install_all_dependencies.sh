#!/bin/bash
################################################################################
# ROS2完整环境自动安装脚本
# 功能：从零开始安装ROS2 Humble + 所有依赖 + 编译工程
# 适用：Ubuntu 22.04 (或20.04/Debian)
################################################################################

set -e  # 遇到错误立即退出

# 颜色定义
RED='\033[0;31m'
GREEN='\033[0;32m'
YELLOW='\033[1;33m'
BLUE='\033[0;34m'
NC='\033[0m' # No Color

echo -e "${BLUE}"
echo "=============================================="
echo "  ROS2 Humble 完整环境自动安装"
echo "  预计时间：30-60分钟（取决于网速）"
echo "=============================================="
echo -e "${NC}"

# 检查Ubuntu版本
echo -e "${YELLOW}[1/10] 检查系统版本...${NC}"
if [ -f /etc/os-release ]; then
    . /etc/os-release
    echo "系统：$NAME $VERSION"
    if [[ "$VERSION_ID" != "22.04" && "$VERSION_ID" != "20.04" ]]; then
        echo -e "${YELLOW}警告：推荐使用Ubuntu 22.04，当前版本可能有兼容性问题${NC}"
        read -p "继续安装？(y/n) " -n 1 -r
        echo
        if [[ ! $REPLY =~ ^[Yy]$ ]]; then
            exit 1
        fi
    fi
else
    echo -e "${RED}❌ 无法检测系统版本${NC}"
    exit 1
fi

# 更新系统
echo -e "${YELLOW}[2/10] 更新系统包列表...${NC}"
sudo apt update

# 安装基础工具
echo -e "${YELLOW}[3/10] 安装基础工具...${NC}"
sudo apt install -y \
    curl \
    gnupg \
    lsb-release \
    software-properties-common \
    build-essential \
    git \
    wget

# 添加ROS2仓库
echo -e "${YELLOW}[4/10] 添加ROS2官方仓库...${NC}"
sudo curl -sSL https://raw.githubusercontent.com/ros/rosdistro/master/ros.key \
    -o /usr/share/keyrings/ros-archive-keyring.gpg

echo "deb [arch=$(dpkg --print-architecture) signed-by=/usr/share/keyrings/ros-archive-keyring.gpg] \
http://packages.ros.org/ros2/ubuntu $(lsb_release -cs) main" | \
sudo tee /etc/apt/sources.list.d/ros2.list > /dev/null

sudo apt update

# 安装ROS2 Humble
echo -e "${YELLOW}[5/10] 安装ROS2 Humble Desktop（约1GB，需时10-20分钟）...${NC}"
echo "这是最耗时的步骤，请耐心等待..."

sudo apt install -y ros-humble-desktop

# 安装开发工具
echo -e "${YELLOW}[6/10] 安装ROS2开发工具...${NC}"
sudo apt install -y \
    python3-colcon-common-extensions \
    python3-rosdep \
    python3-vcstool

# 初始化rosdep
echo -e "${YELLOW}[7/10] 初始化rosdep...${NC}"
if [ ! -f /etc/ros/rosdep/sources.list.d/20-default.list ]; then
    sudo rosdep init
fi
rosdep update

# 安装项目依赖
echo -e "${YELLOW}[8/10] 安装项目所需依赖包...${NC}"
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
    tmux

# 配置环境变量
echo -e "${YELLOW}[9/10] 配置环境变量...${NC}"
if ! grep -q "source /opt/ros/humble/setup.bash" ~/.bashrc; then
    echo "" >> ~/.bashrc
    echo "# ROS2 Humble" >> ~/.bashrc
    echo "source /opt/ros/humble/setup.bash" >> ~/.bashrc
    echo "export RMW_IMPLEMENTATION=rmw_cyclonedds_cpp" >> ~/.bashrc
fi

# 配置虚拟CAN
echo -e "${YELLOW}[10/10] 配置虚拟CAN接口...${NC}"
sudo modprobe vcan || echo "vcan模块加载失败，继续..."
if ! ip link show vcan0 &> /dev/null; then
    sudo ip link add dev vcan0 type vcan
    sudo ip link set up vcan0
fi

# 完成
echo ""
echo -e "${GREEN}"
echo "=============================================="
echo "  ✅ 安装完成！"
echo "=============================================="
echo -e "${NC}"
echo ""
echo "📝 下一步操作："
echo ""
echo "1. 重新加载环境变量："
echo "   source ~/.bashrc"
echo ""
echo "2. 编译项目："
echo "   cd $(dirname $(dirname $(readlink -f $0)))"
echo "   colcon build --symlink-install"
echo ""
echo "3. 运行项目："
echo "   source install/setup.bash"
echo "   ros2 launch robot_bringup robot_sim.launch.py"
echo ""
echo "或者直接运行："
echo "   ./scripts/build_and_run.sh"
echo ""

# 创建一键编译运行脚本
SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
PROJECT_DIR="$(dirname "$SCRIPT_DIR")"

cat > "$SCRIPT_DIR/build_and_run.sh" << 'EOFSCRIPT'
#!/bin/bash
# 一键编译并运行

set -e

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
PROJECT_DIR="$(dirname "$SCRIPT_DIR")"

echo "=============================================="
echo "  编译并运行项目"
echo "=============================================="

cd "$PROJECT_DIR"

# 加载ROS2环境
source /opt/ros/humble/setup.bash
export RMW_IMPLEMENTATION=rmw_cyclonedds_cpp

# 编译
echo "📦 编译中..."
colcon build --symlink-install

# 加载项目环境
source install/setup.bash

# 配置vcan
echo "🔗 配置虚拟CAN..."
if ! ip link show vcan0 &> /dev/null; then
    sudo ip link add dev vcan0 type vcan
    sudo ip link set up vcan0
fi

# 运行
echo "🚀 启动仿真..."
echo ""
echo "提示："
echo "- Gazebo窗口需要等待10-30秒启动"
echo "- RViz2会自动打开"
echo "- 在RViz2中可以设置导航目标"
echo ""
echo "按Ctrl+C停止"
echo ""

ros2 launch robot_bringup robot_sim.launch.py
EOFSCRIPT

chmod +x "$SCRIPT_DIR/build_and_run.sh"

echo "✅ 已创建一键运行脚本: $SCRIPT_DIR/build_and_run.sh"


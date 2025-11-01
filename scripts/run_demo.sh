#!/bin/bash
###############################################################################
# 一键启动演示脚本
# 自动配置环境、启动仿真、显示监控信息
###############################################################################

set -e

# 颜色定义
RED='\033[0;31m'
GREEN='\033[0;32m'
YELLOW='\033[1;33m'
BLUE='\033[0;34m'
NC='\033[0m' # No Color

echo -e "${BLUE}"
echo "=============================================="
echo "  ROS2 + RK3588 + CAN 轮式机器人演示"
echo "=============================================="
echo -e "${NC}"

# 1. 检查ROS2环境
echo -e "${YELLOW}[1/5] 检查ROS2环境...${NC}"
if [ -z "$ROS_DISTRO" ]; then
    echo -e "${RED}❌ ROS2环境未配置${NC}"
    echo "请运行: source /opt/ros/humble/setup.bash"
    exit 1
fi
echo -e "${GREEN}✅ ROS2 $ROS_DISTRO 已就绪${NC}"

# 2. 配置虚拟CAN
echo -e "${YELLOW}[2/5] 配置虚拟CAN接口...${NC}"
if ! ip link show vcan0 &> /dev/null; then
    echo "需要sudo权限配置vcan0..."
    sudo ./setup_vcan.sh
fi
echo -e "${GREEN}✅ vcan0 已配置${NC}"

# 3. 编译工程
echo -e "${YELLOW}[3/5] 编译ROS2工程...${NC}"
cd $(dirname $0)/..
if [ ! -d "install" ]; then
    colcon build --symlink-install
else
    echo "工程已编译，跳过（如需重新编译：colcon build --symlink-install）"
fi
source install/setup.bash
echo -e "${GREEN}✅ 编译完成${NC}"

# 4. 启动仿真
echo -e "${YELLOW}[4/5] 启动Gazebo仿真...${NC}"
echo "正在启动，请等待Gazebo窗口打开..."

# 使用tmux创建多窗格终端
if command -v tmux &> /dev/null; then
    # 创建新会话
    tmux new-session -d -s robot_demo
    
    # 窗格1：主程序
    tmux send-keys -t robot_demo "source install/setup.bash && ros2 launch robot_bringup robot_sim.launch.py" C-m
    
    # 等待启动
    sleep 5
    
    # 窗格2：CAN监控
    tmux split-window -h -t robot_demo
    tmux send-keys -t robot_demo "candump vcan0" C-m
    
    # 窗格3：ROS2话题监控
    tmux split-window -v -t robot_demo
    tmux send-keys -t robot_demo "source install/setup.bash && ros2 topic list" C-m
    
    # 附加到会话
    echo -e "${GREEN}✅ 仿真已启动（tmux会话）${NC}"
    echo "按 Ctrl+B 然后 D 退出tmux（后台运行）"
    tmux attach -t robot_demo
else
    # 无tmux，直接启动
    ros2 launch robot_bringup robot_sim.launch.py &
    LAUNCH_PID=$!
    
    sleep 10
    
    # 打印监控命令
    echo -e "${GREEN}✅ 仿真已启动（PID: $LAUNCH_PID）${NC}"
    echo ""
    echo "打开新终端运行以下命令："
    echo "  1. 监控CAN总线：candump vcan0"
    echo "  2. 查看话题：ros2 topic list"
    echo "  3. 发送导航目标：ros2 run nav2_simple_commander nav_to_pose"
    echo ""
    echo "按Ctrl+C停止演示"
    wait $LAUNCH_PID
fi

# 5. 清理
echo -e "${YELLOW}[5/5] 清理环境...${NC}"
pkill -f gazebo
echo -e "${GREEN}✅ 演示结束${NC}"


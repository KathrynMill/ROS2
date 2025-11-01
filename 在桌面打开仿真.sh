#!/bin/bash

echo "========================================="
echo "在你的主屏幕上启动Gazebo仿真"
echo "========================================="

# 停止旧容器
echo "[1/5] 停止旧容器..."
cd /home/aa/桌面/新建文件夹/ros2_rk3588_autonomous_robot
docker compose down

# 启动新容器
echo "[2/5] 启动Docker容器（已配置X11授权）..."
docker compose up -d
sleep 3

# 编译
echo "[3/5] 编译ROS2项目..."
docker exec ros2_rk3588_robot bash -c "cd /workspace && source /opt/ros/humble/setup.bash && colcon build --symlink-install"

# 清理旧进程
echo "[4/5] 清理旧进程..."
docker exec ros2_rk3588_robot pkill -9 gzserver 2>/dev/null || true
docker exec ros2_rk3588_robot pkill -9 gzclient 2>/dev/null || true
sleep 2

# 启动仿真
echo "[5/5] 启动Gazebo仿真（VNC显示器）..."
docker exec ros2_rk3588_robot bash -c "
    export DISPLAY=:1
    source /opt/ros/humble/setup.bash
    source /workspace/install/setup.bash
    ros2 launch robot_bringup robot_sim.launch.py
" &

echo ""
echo "========================================="
echo "✅ 启动完成！"
echo "========================================="
echo ""
echo "🎉 Gazebo正在VNC显示器中运行！"
echo ""
echo "📺 打开VNC客户端连接："
echo "   地址: localhost:5901"
echo "   密码: vnc123456"
echo ""
echo "⏱️  请等待10-15秒，Gazebo窗口会出现在VNC中"
echo ""
echo "🛑 要停止仿真，按 Ctrl+C 或运行："
echo "   docker exec ros2_rk3588_robot pkill -9 gzserver"
echo ""


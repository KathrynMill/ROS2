#!/bin/bash

echo "========================================="
echo "启动完整Gazebo仿真（带VNC显示）"
echo "========================================="

# 1. 确保容器运行
echo "[1/5] 检查Docker容器..."
if ! docker ps | grep -q ros2_rk3588_robot; then
    echo "容器未运行，正在启动..."
    cd /home/aa/桌面/新建文件夹/ros2_rk3588_autonomous_robot
    docker compose up -d
    sleep 3
fi

# 2. 重新编译
echo "[2/5] 重新编译ROS2项目..."
docker exec ros2_rk3588_robot bash -c "cd /workspace && source /opt/ros/humble/setup.bash && colcon build --symlink-install"

# 3. 清理旧的Gazebo进程
echo "[3/5] 清理旧进程..."
docker exec ros2_rk3588_robot bash -c "pkill -9 gzserver || true"
docker exec ros2_rk3588_robot bash -c "pkill -9 gzclient || true"
docker exec ros2_rk3588_robot bash -c "pkill -9 ros2 || true"
sleep 2

# 4. 启动Gazebo服务器（后台）
echo "[4/5] 启动Gazebo服务器..."
docker exec -d ros2_rk3588_robot bash -c "
    export DISPLAY=:1
    export QT_X11_NO_MITSHM=1
    source /opt/ros/humble/setup.bash
    source /workspace/install/setup.bash
    ros2 launch robot_bringup robot_sim.launch.py
"

echo "等待Gazebo服务器启动..."
sleep 8

# 5. 启动Gazebo客户端（GUI）
echo "[5/5] 启动Gazebo GUI..."
docker exec -d ros2_rk3588_robot bash -c "
    export DISPLAY=:1
    export QT_X11_NO_MITSHM=1
    gzclient
"

sleep 3

echo ""
echo "========================================="
echo "✅ 启动完成！"
echo "========================================="
echo ""
echo "📺 现在打开VNC客户端："
echo "   地址: localhost:5901"
echo "   密码: 123456"
echo ""
echo "🤖 你应该能看到Gazebo窗口和机器人"
echo ""
echo "📊 检查状态："
echo "   docker exec ros2_rk3588_robot ps aux | grep gz"
echo ""
echo "🛑 停止仿真："
echo "   docker exec ros2_rk3588_robot pkill -9 gzserver"
echo "   docker exec ros2_rk3588_robot pkill -9 gzclient"
echo ""




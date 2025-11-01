#!/bin/bash

echo "========================================="
echo "🤖 ROS2自主机器人 - 最终演示方案"
echo "========================================="
echo ""
echo "因为GUI显示问题，我们将："
echo "1. 运行完整的Gazebo仿真（无头模式）"
echo "2. 收集所有传感器数据和话题"
echo "3. 生成详细的运行报告"
echo ""

cd /home/aa/桌面/新建文件夹/ros2_rk3588_autonomous_robot

# 启动仿真
echo "[1/4] 启动Gazebo仿真（无头模式）..."
docker compose up -d
sleep 3

docker exec -d ros2_rk3588_robot bash -c "
    source /opt/ros/humble/setup.bash
    source /workspace/install/setup.bash
    ros2 launch robot_bringup robot_sim.launch.py
"

echo "等待仿真初始化..."
sleep 15

# 检查状态
echo ""
echo "[2/4] 检查仿真状态..."
echo "━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━"
docker exec ros2_rk3588_robot bash -c "
    source /opt/ros/humble/setup.bash
    source /workspace/install/setup.bash
    echo '✅ Gazebo进程:'
    ps aux | grep gzserver | grep -v grep | wc -l
    echo ''
    echo '✅ ROS2话题列表:'
    ros2 topic list | grep -E 'cmd_vel|odom|scan|camera|imu'
    echo ''
    echo '✅ 机器人TF树:'
    ros2 run tf2_tools view_frames.py 2>/dev/null &
    sleep 3
    echo 'TF树已生成'
"

# 发送导航命令
echo ""
echo "[3/4] 测试机器人运动..."
docker exec ros2_rk3588_robot bash -c "
    source /opt/ros/humble/setup.bash
    ros2 topic pub --once /cmd_vel geometry_msgs/msg/Twist '{linear: {x: 0.5, y: 0.0, z: 0.0}, angular: {x: 0.0, y: 0.0, z: 0.3}}'
"
echo "✅ 已发送运动命令"

sleep 5

# 生成报告
echo ""
echo "[4/4] 生成演示报告..."
docker exec ros2_rk3588_robot bash -c "
    source /opt/ros/humble/setup.bash
    source /workspace/install/setup.bash
    
    echo '=========================================' > /workspace/demo_report.txt
    echo 'ROS2 自主机器人仿真报告' >> /workspace/demo_report.txt
    echo '=========================================' >> /workspace/demo_report.txt
    echo '' >> /workspace/demo_report.txt
    echo '生成时间: $(date)' >> /workspace/demo_report.txt
    echo '' >> /workspace/demo_report.txt
    
    echo '【1】运行进程' >> /workspace/demo_report.txt
    ps aux | grep -E 'gzserver|ros2|controller' | grep -v grep >> /workspace/demo_report.txt
    echo '' >> /workspace/demo_report.txt
    
    echo '【2】ROS2话题' >> /workspace/demo_report.txt
    ros2 topic list >> /workspace/demo_report.txt
    echo '' >> /workspace/demo_report.txt
    
    echo '【3】传感器数据示例' >> /workspace/demo_report.txt
    echo '--- LiDAR扫描 ---' >> /workspace/demo_report.txt
    timeout 2 ros2 topic echo /scan --once >> /workspace/demo_report.txt 2>&1 || echo '(等待数据...)' >> /workspace/demo_report.txt
    echo '' >> /workspace/demo_report.txt
    
    echo '--- 里程计 ---' >> /workspace/demo_report.txt
    timeout 2 ros2 topic echo /odom --once >> /workspace/demo_report.txt 2>&1 || echo '(等待数据...)' >> /workspace/demo_report.txt
    echo '' >> /workspace/demo_report.txt
    
    echo '【4】节点图' >> /workspace/demo_report.txt
    ros2 node list >> /workspace/demo_report.txt
    echo '' >> /workspace/demo_report.txt
    
    echo '报告生成完成！' >> /workspace/demo_report.txt
"

cp /home/aa/桌面/新建文件夹/ros2_rk3588_autonomous_robot/demo_report.txt /home/aa/桌面/demo_report.txt 2>/dev/null

echo ""
echo "========================================="
echo "✅ 演示完成！"
echo "========================================="
echo ""
echo "📊 查看完整报告："
echo "   cat /home/aa/桌面/demo_report.txt"
echo ""
echo "🔍 实时查看话题数据："
echo "   docker exec -it ros2_rk3588_robot bash"
echo "   source /opt/ros/humble/setup.bash"
echo "   ros2 topic echo /scan"
echo ""
echo "🛑 停止仿真："
echo "   docker exec ros2_rk3588_robot pkill -9 gzserver"
echo ""




# ROS2 RK3588 自主移动机器人项目

基于ROS2 Humble的自主移动机器人仿真与导航系统，包含完整的Gazebo仿真环境、Navigation2导航堆栈、传感器融合和多传感器支持。

## 🚀 项目特性

- **完整仿真环境**：Gazebo仿真，包含障碍物场景和动态环境
- **自主导航**：Navigation2导航堆栈，支持路径规划与避障
- **多传感器融合**：LiDAR、IMU、深度相机（Intel RealSense D435i虚拟）
- **ROS2控制**：ros2_control框架，差速驱动控制
- **Docker支持**：完整的Docker容器化部署方案

## 📋 系统要求

- **ROS2发行版**：Humble Hawksbill (Ubuntu 22.04)
- **Gazebo**：Gazebo Classic (Garden/Harmonic兼容)
- **Docker**：Docker & Docker Compose
- **系统**：Ubuntu 22.04或更高版本

## 🏗️ 项目结构

```
ros2_rk3588_autonomous_robot/
├── src/
│   ├── robot_description/      # 机器人URDF模型
│   │   ├── urdf/              # URDF/Xacro文件
│   │   ├── worlds/            # Gazebo世界文件
│   │   └── meshes/            # 3D网格模型
│   ├── robot_bringup/         # 启动文件与配置
│   │   ├── launch/            # Launch文件
│   │   ├── config/            # 配置文件（Navigation2等）
│   │   └── rviz/              # RViz配置
│   ├── robot_navigation/      # 导航相关包
│   ├── robot_hardware/        # 硬件接口（CAN总线等）
│   └── robot_control/         # 控制算法
├── docker-compose.yml         # Docker编排配置
├── Dockerfile                 # Docker镜像构建
└── README.md                  # 本文档
```

## 🚀 快速开始

### 方式1：Docker容器运行（推荐）

```bash
# 构建并启动容器
cd ros2_rk3588_autonomous_robot
docker compose up -d

# 进入容器
docker exec -it ros2_rk3588_robot bash

# 编译项目
cd /workspace
source /opt/ros/humble/setup.bash
colcon build --symlink-install

# 启动仿真
source install/setup.bash
ros2 launch robot_bringup robot_sim.launch.py
```

### 方式2：本地ROS2环境

```bash
# 安装ROS2 Humble（如未安装）
sudo apt update
sudo apt install ros-humble-desktop

# 编译项目
cd ros2_rk3588_autonomous_robot
source /opt/ros/humble/setup.bash
colcon build --symlink-install

# 启动仿真
source install/setup.bash
ros2 launch robot_bringup robot_sim.launch.py
```

## 📊 机器人参数

- **底座尺寸**：1.2m × 1.0m × 0.5m
- **驱动方式**：四轮差速驱动
- **轮径**：0.05m
- **最大速度**：0.5 m/s
- **最大角速度**：1.0 rad/s
- **传感器**：
  - LiDAR（360°扫描，10m范围）
  - IMU（9轴惯性测量单元）
  - 深度相机（640×480，模拟Intel RealSense D435i）

## 🎮 控制机器人

### 键盘控制
```bash
ros2 run teleop_twist_keyboard teleop_twist_keyboard --ros-args -r /cmd_vel:=/cmd_vel_nav
```

### 发送速度指令
```bash
ros2 topic pub /cmd_vel geometry_msgs/msg/Twist "{linear: {x: 0.5, y: 0.0, z: 0.0}, angular: {x: 0.0, y: 0.0, z: 0.5}}"
```

### Navigation2目标点导航
```bash
ros2 action send_goal /navigate_to_pose nav2_msgs/action/NavigateToPose "{pose: {header: {frame_id: 'map'}, pose: {position: {x: 2.0, y: 1.0, z: 0.0}, orientation: {w: 1.0}}}}"
```

## 🔧 配置说明

### Navigation2参数
配置文件位于：`src/robot_bringup/config/nav2_params.yaml`

主要参数：
- **全局路径规划器**：NavFn
- **局部路径规划器**：DWB
- **代价地图**：可配置的膨胀半径和障碍物阈值
- **速度限制**：最大线速度0.5m/s，最大角速度1.0rad/s

### 控制器配置
配置文件位于：`src/robot_bringup/config/controllers.yaml`

包含：
- `diff_drive_controller`：差速驱动控制器
- `joint_state_broadcaster`：关节状态发布器

## 🐳 Docker配置

### 查看运行中的容器
```bash
docker ps | grep ros2_rk3588_robot
```

### 查看日志
```bash
docker logs ros2_rk3588_robot
```

### 停止容器
```bash
docker compose down
```

## 📝 开发指南

### 添加新传感器
1. 在`robot_description/urdf/robot.urdf.xacro`中添加传感器链接和关节
2. 添加对应的Gazebo插件配置
3. 更新传感器相关的启动文件

### 修改导航参数
编辑`src/robot_bringup/config/nav2_params.yaml`，重启仿真即可生效。

## 🐛 故障排除

### Gazebo无法启动
- 检查Docker容器是否正确运行
- 确认DISPLAY环境变量设置正确
- 查看日志：`docker logs ros2_rk3588_robot`

### 机器人未显示
- 等待spawn延迟完成（默认10秒）
- 检查`/robot_description`话题是否有内容：`ros2 topic echo /robot_description --once`
- 查看spawn_entity日志

### 导航不工作
- 确认map_server已启动
- 检查costmap是否正常更新
- 查看Navigation2节点状态：`ros2 node list`

## 📄 许可证

本项目采用MIT许可证。

## 🤝 贡献

欢迎提交Issue和Pull Request！

## 📧 联系方式

- GitHub: [KathrynMill/ROS2](https://github.com/KathrynMill/ROS2)

## 🙏 致谢

- ROS2社区
- Navigation2团队
- Gazebo仿真平台


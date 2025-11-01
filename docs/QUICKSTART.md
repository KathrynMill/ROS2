# 快速开始指南

> **⏱️ 10分钟内运行起来！**

---

## 一、环境准备（5分钟）

### 1.1 系统要求

- **操作系统**：Ubuntu 22.04 LTS（推荐）
- **ROS版本**：ROS2 Humble Hawksbill
- **内存**：≥8GB
- **存储**：≥20GB可用空间

### 1.2 安装依赖

```bash
# 1. 安装ROS2 Humble（如果未安装）
sudo apt update
sudo apt install software-properties-common
sudo add-apt-repository universe
sudo apt update && sudo apt install curl -y
sudo curl -sSL https://raw.githubusercontent.com/ros/rosdistro/master/ros.key \
  -o /usr/share/keyrings/ros-archive-keyring.gpg
echo "deb [arch=$(dpkg --print-architecture) \
  signed-by=/usr/share/keyrings/ros-archive-keyring.gpg] \
  http://packages.ros.org/ros2/ubuntu $(. /etc/os-release && echo $UBUNTU_CODENAME) main" | \
  sudo tee /etc/apt/sources.list.d/ros2.list > /dev/null
sudo apt update
sudo apt install ros-humble-desktop -y

# 2. 安装导航和控制包
sudo apt install -y \
  ros-humble-navigation2 \
  ros-humble-nav2-bringup \
  ros-humble-ros2-control \
  ros-humble-ros2-controllers \
  ros-humble-gazebo-ros-pkgs \
  ros-humble-rmw-cyclonedds-cpp

# 3. 安装CAN工具
sudo apt install -y can-utils

# 4. 安装开发工具
sudo apt install -y \
  python3-colcon-common-extensions \
  python3-rosdep \
  git \
  tmux

# 5. 配置环境变量
echo "source /opt/ros/humble/setup.bash" >> ~/.bashrc
echo "export RMW_IMPLEMENTATION=rmw_cyclonedds_cpp" >> ~/.bashrc
source ~/.bashrc
```

---

## 二、下载代码（1分钟）

```bash
# 克隆仓库
cd ~/
git clone https://github.com/yourusername/ros2_rk3588_robot.git
cd ros2_rk3588_robot
```

---

## 三、配置虚拟CAN（1分钟）

```bash
# 运行配置脚本（需要sudo）
cd scripts
sudo ./setup_vcan.sh

# 验证配置
ip link show vcan0
# 应该看到：vcan0: <NOARP,UP,LOWER_UP> ...

# 测试CAN通信
# 终端1：监听
candump vcan0

# 终端2：发送测试帧
cansend vcan0 100#1122334455667788

# 如果终端1显示收到帧，说明配置成功
```

---

## 四、编译工程（2分钟）

```bash
cd ~/ros2_rk3588_robot

# 编译
colcon build --symlink-install

# 加载环境
source install/setup.bash
```

**常见问题**：
- 如果提示缺少依赖：`rosdep install --from-paths src --ignore-src -r -y`
- 如果编译错误：检查是否安装了所有依赖包

---

## 五、启动演示（1分钟）

### 方法1：一键启动（推荐）

```bash
./scripts/run_demo.sh
```

**这个脚本会自动**：
- 检查环境
- 配置vcan0
- 启动Gazebo仿真
- 打开RViz2可视化
- 显示CAN总线监控

### 方法2：手动启动

```bash
# 终端1：启动仿真
source install/setup.bash
ros2 launch robot_bringup robot_sim.launch.py

# 终端2：监控CAN总线
candump vcan0

# 终端3：监控ROS2话题
ros2 topic list
ros2 topic echo /joint_states
```

---

## 六、功能测试

### 6.1 检查系统状态

```bash
# 查看节点
ros2 node list

# 应该看到：
# /robot_state_publisher
# /controller_manager
# /gazebo
# /can_monitor
# ...

# 查看话题
ros2 topic list

# 应该看到：
# /cmd_vel
# /joint_states
# /scan
# /odom
# ...
```

### 6.2 手动控制机器人

```bash
# 使用键盘控制
ros2 run teleop_twist_keyboard teleop_twist_keyboard

# 或使用命令行发布速度
ros2 topic pub /cmd_vel geometry_msgs/msg/Twist \
  "{linear: {x: 0.5}, angular: {z: 0.0}}" --once
```

### 6.3 自主导航测试

**方法1：RViz2图形界面**
1. 在RViz2中点击 "2D Pose Estimate"
2. 在地图上标定机器人初始位置
3. 点击 "Nav2 Goal"
4. 在地图上点击目标位置
5. 观察机器人自主导航

**方法2：命令行**
```bash
ros2 run nav2_simple_commander nav_to_pose
```

### 6.4 查看CAN通信

打开 `candump vcan0` 的终端，应该看到：

```
vcan0  100   [8]  12 34 00 00 00 00 01 A5    # 电机1控制指令
vcan0  200   [8]  56 78 9A BC DE F0 23 B2    # 电机1反馈数据
vcan0  101   [8]  12 34 00 00 00 00 01 A5    # 电机2控制指令
...
vcan0  300   [8]  E8 03 F4 01 00 00 01 C3    # IMU数据
vcan0  700   [8]  12 34 56 78 02 78 1E 00    # 心跳帧
```

**数据解读**：
- `100-103`：电机控制指令（1kHz频率）
- `200-203`：电机反馈数据（1kHz频率）
- `300`：IMU姿态数据（200Hz频率）
- `700`：系统心跳（10Hz频率）

---

## 七、性能监控

### 7.1 实时性测试

```bash
# CPU占用率
top -H -p $(pgrep -f ros2_control_node)

# 控制循环延迟
ros2 topic hz /joint_states
# 应该显示：average rate: 1000.xxx（1kHz）

# CAN总线统计
ip -s link show vcan0
```

### 7.2 导航性能

```bash
# 观察路径规划频率
ros2 topic hz /plan

# 观察代价地图更新
ros2 topic hz /local_costmap/costmap_updates

# 观察控制器输出
ros2 topic echo /cmd_vel
```

---

## 八、停止演示

```bash
# 如果使用run_demo.sh启动（tmux）
# 按 Ctrl+B 然后 D（Detach）
# 或完全停止：
tmux kill-session -t robot_demo

# 如果手动启动
# 在每个终端按 Ctrl+C

# 清理Gazebo进程（如果卡住）
pkill -9 gazebo
pkill -9 gzserver
pkill -9 gzclient
```

---

## 九、常见问题

### Q1: Gazebo启动很慢或黑屏

**A**: 首次启动会下载模型，耐心等待。如果一直黑屏：
```bash
# 清理Gazebo缓存
rm -rf ~/.gazebo/models/*
# 或使用国内镜像
export GAZEBO_MODEL_DATABASE_URI=http://models.gazebosim.org.cn
```

### Q2: vcan0配置失败

**A**: 检查内核模块：
```bash
# 加载模块
sudo modprobe vcan

# 如果提示模块不存在
sudo apt install linux-modules-extra-$(uname -r)
```

### Q3: ROS2话题没有数据

**A**: 检查DDS配置：
```bash
# 确认使用Cyclone DDS
echo $RMW_IMPLEMENTATION
# 应该输出：rmw_cyclonedds_cpp

# 如果不是，重新设置
export RMW_IMPLEMENTATION=rmw_cyclonedds_cpp
```

### Q4: 编译错误

**A**: 
```bash
# 清理重新编译
rm -rf build install log
colcon build --symlink-install

# 如果提示缺少依赖
rosdep install --from-paths src --ignore-src -r -y
```

---

## 十、下一步

- 📖 阅读[硬件设计文档](HARDWARE_DESIGN.md)了解BOM清单
- 🔧 阅读[软件架构文档](SOFTWARE_ARCHITECTURE.md)了解代码结构
- 🚀 阅读[部署指南](DEPLOYMENT_GUIDE.md)了解真实硬件部署
- 💡 阅读[技术亮点](TECHNICAL_HIGHLIGHTS.md)准备面试

---

## 联系与反馈

- 📧 Email: your_email@example.com
- 🐛 Issues: https://github.com/yourusername/ros2_rk3588_robot/issues
- 📚 Wiki: https://github.com/yourusername/ros2_rk3588_robot/wiki

---

**🎉 恭喜！你已经成功运行了整个系统！**

接下来可以：
1. 修改代码（`src/`目录）
2. 调整参数（`config/`目录）
3. 设计新场景（`worlds/`目录）
4. 录制演示视频（见下一节）


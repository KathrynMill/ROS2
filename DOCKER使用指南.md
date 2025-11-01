# Docker环境使用指南

## ✅ 环境已就绪

- **Docker镜像**: `ros2_rk3588_autonomous_robot-ros2` (4.52GB)
- **容器名称**: `ros2_rk3588_robot`
- **状态**: 运行中

---

## 🚀 快速开始

### 1. 查看容器状态
```bash
docker compose ps
```

### 2. 进入容器
```bash
docker compose exec ros2 bash
```

### 3. 在容器内编译项目
```bash
cd /workspace
source /opt/ros/humble/setup.bash
colcon build --symlink-install
source install/setup.bash
```

### 4. 启动Gazebo仿真
```bash
ros2 launch robot_bringup robot_sim.launch.py
```

---

## 📦 容器管理命令

### 启动容器
```bash
docker compose up -d
```

### 停止容器
```bash
docker compose down
```

### 重启容器
```bash
docker compose restart
```

### 查看日志
```bash
docker compose logs -f
```

### 清理并重建
```bash
docker compose down
docker compose build --no-cache
docker compose up -d
```

---

## 🔧 常用ROS2命令

### 查看话题
```bash
ros2 topic list
```

### 查看节点
```bash
ros2 node list
```

### 手动控制机器人（键盘）
```bash
ros2 run teleop_twist_keyboard teleop_twist_keyboard
```

### 查看TF树
```bash
ros2 run tf2_tools view_frames
```

---

## 📝 项目结构（容器内）

```
/workspace/
├── src/                    # ROS2源码包
│   ├── robot_control/      # 控制节点
│   ├── robot_description/  # 机器人模型(URDF)
│   ├── robot_hardware/     # 硬件接口
│   └── robot_bringup/      # 启动文件
├── build/                  # 编译输出
├── install/                # 安装文件
└── log/                    # 日志文件
```

---

## 🐛 故障排查

### 容器无法启动
```bash
# 查看详细日志
docker logs ros2_rk3588_robot

# 检查镜像
docker images | grep ros2_rk3588
```

### 编译失败
```bash
# 清理编译文件
cd /workspace
rm -rf build install log
colcon build --symlink-install
```

### Gazebo黑屏/无法显示
```bash
# 检查DISPLAY环境变量
echo $DISPLAY

# 给X服务器授权
xhost +local:docker
```

---

## 💡 性能优化

### 限制资源使用
在 `docker-compose.yml` 中添加：
```yaml
services:
  ros2:
    deploy:
      resources:
        limits:
          cpus: '4.0'
          memory: 8G
```

### 使用GPU加速（如果有NVIDIA显卡）
```yaml
services:
  ros2:
    runtime: nvidia
    environment:
      - NVIDIA_VISIBLE_DEVICES=all
```

---

## 📊 系统要求

- **磁盘空间**: 至少10GB可用
- **内存**: 建议8GB+
- **CPU**: 4核+
- **操作系统**: Ubuntu 22.04 / Debian 11+

---

## 🎓 学习资源

- [ROS2 Humble文档](https://docs.ros.org/en/humble/)
- [Gazebo官方教程](https://gazebosim.org/docs)
- [Navigation2文档](https://navigation.ros.org/)

---

## 📞 技术支持

遇到问题请检查：
1. Docker日志: `docker compose logs`
2. ROS2日志: 容器内 `/workspace/log/`
3. 编译输出: 查看终端错误信息


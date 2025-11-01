#!/bin/bash
###############################################################################
# Docker方案：在Ubuntu 25.04上运行ROS2 Humble
# 因为Ubuntu 25.04太新，ROS2 Humble没有官方支持
# 使用Docker容器是最快最可靠的方案
###############################################################################

set -e

SUDO_PASS="123456"
run_sudo() {
    echo "$SUDO_PASS" | sudo -S "$@"
}

echo "=============================================="
echo "  Docker方案安装ROS2"
echo "  适用于Ubuntu 25.04"
echo "=============================================="

# 1. 安装Docker
echo "[1/4] 安装Docker..."
if ! command -v docker &> /dev/null; then
    # 安装Docker依赖
    run_sudo apt update
    run_sudo apt install -y apt-transport-https ca-certificates curl software-properties-common
    
    # 添加Docker GPG密钥
    curl -fsSL https://download.docker.com/linux/ubuntu/gpg | run_sudo gpg --dearmor -o /usr/share/keyrings/docker-archive-keyring.gpg
    
    # 添加Docker仓库（使用ubuntu 24.04 noble的源）
    echo "deb [arch=$(dpkg --print-architecture) signed-by=/usr/share/keyrings/docker-archive-keyring.gpg] \
https://download.docker.com/linux/ubuntu noble stable" | \
    run_sudo tee /etc/apt/sources.list.d/docker.list > /dev/null
    
    run_sudo apt update
    run_sudo apt install -y docker-ce docker-ce-cli containerd.io
    
    # 添加当前用户到docker组
    run_sudo usermod -aG docker $USER
    
    echo "✅ Docker安装完成"
else
    echo "✅ Docker已安装"
fi

# 2. 安装docker-compose
echo "[2/4] 安装docker-compose..."
if ! command -v docker-compose &> /dev/null; then
    run_sudo apt install -y docker-compose-plugin
    echo "✅ docker-compose安装完成"
else
    echo "✅ docker-compose已安装"
fi

# 3. 创建Docker配置
echo "[3/4] 创建Docker容器配置..."

PROJECT_DIR="/home/aa/桌面/新建文件夹/ros2_rk3588_autonomous_robot"

cat > "$PROJECT_DIR/Dockerfile" << 'EOF'
FROM osrf/ros:humble-desktop-full

# 安装项目依赖
RUN apt-get update && apt-get install -y \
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
    can-utils \
    && rm -rf /var/lib/apt/lists/*

# 配置环境
RUN echo "source /opt/ros/humble/setup.bash" >> /root/.bashrc
RUN echo "export RMW_IMPLEMENTATION=rmw_cyclonedds_cpp" >> /root/.bashrc

WORKDIR /workspace

CMD ["/bin/bash"]
EOF

cat > "$PROJECT_DIR/docker-compose.yml" << 'EOF'
version: '3'

services:
  ros2:
    build: .
    container_name: ros2_robot
    privileged: true
    network_mode: host
    environment:
      - DISPLAY=${DISPLAY}
      - QT_X11_NO_MITSHM=1
      - RMW_IMPLEMENTATION=rmw_cyclonedds_cpp
    volumes:
      - /tmp/.X11-unix:/tmp/.X11-unix:rw
      - ./:/workspace:rw
    command: /bin/bash
EOF

# 4. 创建运行脚本
cat > "$PROJECT_DIR/scripts/run_in_docker.sh" << 'EOF'
#!/bin/bash
# 在Docker容器中编译并运行项目

# 允许X11转发
xhost +local:docker

# 构建Docker镜像（首次需要10-15分钟）
echo "构建Docker镜像..."
docker-compose build

# 进入容器并运行
echo "启动容器并运行项目..."
docker-compose run --rm ros2 bash -c "
    source /opt/ros/humble/setup.bash &&
    cd /workspace &&
    colcon build --symlink-install &&
    source install/setup.bash &&
    ros2 launch robot_bringup robot_sim.launch.py
"
EOF

chmod +x "$PROJECT_DIR/scripts/run_in_docker.sh"

echo ""
echo "=============================================="
echo "  ✅ Docker方案配置完成！"
echo "=============================================="
echo ""
echo "📋 使用方法："
echo ""
echo "1. 重新登录（或运行 newgrp docker）以加载Docker权限"
echo ""
echo "2. 运行项目："
echo "   cd $PROJECT_DIR"
echo "   ./scripts/run_in_docker.sh"
echo ""
echo "⚠️  注意："
echo "- 首次运行会下载Docker镜像（约2GB）"
echo "- 需要10-15分钟构建时间"
echo "- 之后每次运行只需几秒钟"
echo ""


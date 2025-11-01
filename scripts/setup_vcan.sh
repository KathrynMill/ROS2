#!/bin/bash
###############################################################################
# 虚拟CAN接口配置脚本
# 用途：模拟真实CAN硬件，用于仿真测试
# 作者：展示对CAN总线的理解
###############################################################################

set -e  # 遇到错误立即退出

echo "========================================="
echo "  配置虚拟CAN接口（vcan0）"
echo "========================================="

# 检查是否有root权限
if [ "$EUID" -ne 0 ]; then 
    echo "❌ 需要root权限，请使用 sudo ./setup_vcan.sh"
    exit 1
fi

# 1. 加载vcan内核模块
echo "📦 加载vcan内核模块..."
if ! lsmod | grep -q vcan; then
    modprobe vcan
    echo "✅ vcan模块已加载"
else
    echo "✅ vcan模块已存在"
fi

# 2. 创建虚拟CAN接口
echo "🔗 创建虚拟CAN接口 vcan0..."
if ip link show vcan0 &> /dev/null; then
    echo "⚠️  vcan0已存在，先删除..."
    ip link delete vcan0
fi

ip link add dev vcan0 type vcan
echo "✅ vcan0已创建"

# 3. 启动接口
echo "🚀 启动vcan0接口..."
ip link set up vcan0
echo "✅ vcan0已启动"

# 4. 验证配置
echo ""
echo "📊 接口状态："
ip -details link show vcan0
echo ""

# 5. 测试指令
echo "========================================="
echo "  配置完成！"
echo "========================================="
echo ""
echo "🧪 测试命令："
echo "  # 监听CAN总线（新终端）："
echo "  candump vcan0"
echo ""
echo "  # 发送测试帧（新终端）："
echo "  cansend vcan0 100#1122334455667788"
echo ""
echo "  # 统计信息："
echo "  ip -s link show vcan0"
echo ""
echo "💡 提示："
echo "  - vcan0是纯软件实现，不需要真实CAN硬件"
echo "  - 数据只在本地回环，不会发送到物理总线"
echo "  - 适合仿真测试和代码调试"
echo ""
echo "🔄 如需真实硬件CAN接口，请运行："
echo "  sudo ip link set can0 type can bitrate 1000000"
echo "  sudo ip link set up can0"
echo ""

# 6. 安装can-utils（如果未安装）
if ! command -v candump &> /dev/null; then
    echo "⚠️  未检测到can-utils工具包"
    echo "📦 安装命令："
    echo "  sudo apt update && sudo apt install can-utils"
fi


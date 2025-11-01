#!/bin/bash
################################################################################
# 演示视频录制脚本
# 自动录制整个屏幕，用于制作演示视频
################################################################################

set -e

RED='\033[0;31m'
GREEN='\033[0;32m'
YELLOW='\033[1;33m'
BLUE='\033[0;34m'
NC='\033[0m'

echo -e "${BLUE}"
echo "=============================================="
echo "  演示视频录制助手"
echo "=============================================="
echo -e "${NC}"

# 检查录屏工具
echo -e "${YELLOW}检查录屏工具...${NC}"

RECORDER=""

# 检查OBS Studio
if command -v obs &> /dev/null; then
    RECORDER="obs"
    echo "✅ 找到 OBS Studio"
# 检查SimpleScreenRecorder
elif command -v simplescreenrecorder &> /dev/null; then
    RECORDER="simplescreenrecorder"
    echo "✅ 找到 SimpleScreenRecorder"
# 检查FFmpeg
elif command -v ffmpeg &> /dev/null; then
    RECORDER="ffmpeg"
    echo "✅ 找到 FFmpeg"
else
    echo -e "${RED}❌ 未找到录屏工具${NC}"
    echo ""
    echo "请安装以下工具之一："
    echo ""
    echo "方案1: OBS Studio（推荐，功能强大）"
    echo "  sudo apt install obs-studio"
    echo ""
    echo "方案2: SimpleScreenRecorder（简单易用）"
    echo "  sudo apt install simplescreenrecorder"
    echo ""
    echo "方案3: FFmpeg（命令行）"
    echo "  sudo apt install ffmpeg"
    echo ""
    read -p "现在安装 SimpleScreenRecorder？(y/n) " -n 1 -r
    echo
    if [[ $REPLY =~ ^[Yy]$ ]]; then
        sudo apt update
        sudo apt install -y simplescreenrecorder
        RECORDER="simplescreenrecorder"
    else
        exit 1
    fi
fi

# 输出文件
OUTPUT_DIR="$HOME/Videos/robot_demo"
mkdir -p "$OUTPUT_DIR"
OUTPUT_FILE="$OUTPUT_DIR/demo_$(date +%Y%m%d_%H%M%S).mp4"

echo ""
echo -e "${GREEN}准备录制...${NC}"
echo ""
echo "📁 输出目录: $OUTPUT_DIR"
echo "📹 输出文件: $(basename $OUTPUT_FILE)"
echo ""

# 根据不同工具启动录制
case $RECORDER in
    obs)
        echo -e "${YELLOW}启动 OBS Studio...${NC}"
        echo ""
        echo "📋 录制步骤："
        echo "1. 在OBS中设置场景和源"
        echo "2. 点击"开始录制""
        echo "3. 运行演示"
        echo "4. 点击"停止录制""
        echo ""
        obs &
        ;;
    
    simplescreenrecorder)
        echo -e "${YELLOW}启动 SimpleScreenRecorder...${NC}"
        echo ""
        echo "📋 录制步骤："
        echo "1. 选择录制区域（全屏或窗口）"
        echo "2. 设置视频参数："
        echo "   - 容器：MP4"
        echo "   - 编码：H.264"
        echo "   - 帧率：30"
        echo "   - 分辨率：1920x1080"
        echo "3. 点击"Continue"和"Start recording""
        echo "4. 运行演示"
        echo "5. 按F10停止录制"
        echo ""
        simplescreenrecorder &
        ;;
    
    ffmpeg)
        echo -e "${YELLOW}使用 FFmpeg 录制屏幕...${NC}"
        echo ""
        echo "⚠️  注意："
        echo "- 将录制整个屏幕"
        echo "- 按 Ctrl+C 停止录制"
        echo "- 录制完成后按回车退出"
        echo ""
        echo "3秒后开始录制..."
        sleep 3
        
        # 获取屏幕分辨率
        SCREEN_RES=$(xdpyinfo | grep dimensions | awk '{print $2}')
        
        echo "🔴 录制中..."
        ffmpeg -f x11grab -r 30 -s $SCREEN_RES -i :0.0 \
               -vcodec libx264 -preset ultrafast -crf 18 \
               -pix_fmt yuv420p "$OUTPUT_FILE"
        
        echo ""
        echo -e "${GREEN}✅ 录制完成！${NC}"
        echo "📁 文件位置: $OUTPUT_FILE"
        ;;
esac

# 等待录制完成
if [ "$RECORDER" != "ffmpeg" ]; then
    echo ""
    echo "等待录制完成..."
    echo "完成后请按回车键"
    read
fi

# 检查文件
echo ""
echo "🔍 查找录制的视频文件..."
LATEST_VIDEO=$(find "$OUTPUT_DIR" -name "*.mp4" -type f -printf '%T@ %p\n' | sort -n | tail -1 | cut -f2- -d" ")

if [ -f "$LATEST_VIDEO" ]; then
    FILE_SIZE=$(du -h "$LATEST_VIDEO" | cut -f1)
    echo -e "${GREEN}✅ 找到视频文件：${NC}"
    echo "   📁 $LATEST_VIDEO"
    echo "   📏 大小: $FILE_SIZE"
    echo ""
    echo "💡 提示："
    echo "   - 使用VLC播放器查看: vlc '$LATEST_VIDEO'"
    echo "   - 使用默认播放器: xdg-open '$LATEST_VIDEO'"
else
    echo -e "${YELLOW}⚠️  未找到视频文件${NC}"
    echo "   请检查录制工具的输出目录"
fi

echo ""
echo "=============================================="
echo "  录制完成"
echo "=============================================="


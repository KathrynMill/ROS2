#!/usr/bin/env python3
"""
机器人仿真启动文件
"""

from launch import LaunchDescription
from launch.actions import DeclareLaunchArgument, IncludeLaunchDescription, ExecuteProcess, TimerAction, RegisterEventHandler
from launch.conditions import IfCondition
from launch.event_handlers import OnProcessExit
from launch.launch_description_sources import PythonLaunchDescriptionSource
from launch.substitutions import LaunchConfiguration, PathJoinSubstitution, Command
from launch_ros.actions import Node
from launch_ros.substitutions import FindPackageShare
from ament_index_python.packages import get_package_share_directory
import os


def generate_launch_description():
    # 获取包路径
    pkg_robot_bringup = get_package_share_directory('robot_bringup')
    pkg_robot_description = get_package_share_directory('robot_description')
    
    # 参数
    use_sim_time = LaunchConfiguration('use_sim_time', default='true')
    use_rviz = LaunchConfiguration('rviz', default='false')
    
    # 机器人描述文件 - 使用Command读取xacro
    urdf_file_path = os.path.join(pkg_robot_description, 'urdf', 'robot.urdf.xacro')
    robot_description_content = Command(['xacro ', urdf_file_path])
    
    # ros2_control 配置
    controllers_file = PathJoinSubstitution([
        FindPackageShare('robot_bringup'),
        'config', 'controllers.yaml'
    ])
    
    # DDS 配置（性能优化）
    cyclonedds_config = PathJoinSubstitution([
        FindPackageShare('robot_bringup'),
        'config', 'cyclonedds.xml'
    ])
    
    # Gazebo世界文件
    world_file = PathJoinSubstitution([
        FindPackageShare('robot_description'),
        'worlds', 'obstacle_course.world'
    ])
    
    return LaunchDescription([
        # 参数声明
        DeclareLaunchArgument(
            'use_sim_time',
            default_value='true',
            description='Use simulation time'),
        
        DeclareLaunchArgument(
            'rviz',
            default_value='true',
            description='Launch RViz2'),
        
        # Gazebo 服务器
        IncludeLaunchDescription(
            PythonLaunchDescriptionSource([
                FindPackageShare('gazebo_ros'),
                '/launch/gzserver.launch.py'
            ]),
            launch_arguments={
                'world': world_file,
                'verbose': 'false'
            }.items()
        ),
        
        # Gazebo 客户端
        IncludeLaunchDescription(
            PythonLaunchDescriptionSource([
                FindPackageShare('gazebo_ros'),
                '/launch/gzclient.launch.py'
            ])
        ),
        
        # Robot State Publisher - 发布机器人描述
        Node(
            package='robot_state_publisher',
            executable='robot_state_publisher',
            name='robot_state_publisher',
            output='screen',
            parameters=[{
                'robot_description': robot_description_content,
                'use_sim_time': use_sim_time
            }]
        ),
        
        # 延迟10秒再spawn机器人，确保Gazebo服务完全就绪
        TimerAction(
            period=10.0,
            actions=[
                Node(
                    package='gazebo_ros',
                    executable='spawn_entity.py',
                    arguments=[
                        '-topic', 'robot_description',
                        '-entity', 'rk3588_robot',
                        '-x', '0', '-y', '0', '-z', '0.2'
                    ],
                    output='screen'
                )
            ]
        ),
        
        # Controller Manager
        Node(
            package='controller_manager',
            executable='ros2_control_node',
            parameters=[controllers_file, {'use_sim_time': use_sim_time}],
            output='screen'
        ),
        
        # 差速控制器
        Node(
            package='controller_manager',
            executable='spawner',
            arguments=['diff_drive_controller'],
            output='screen'
        ),
        
        # 关节状态广播器
        Node(
            package='controller_manager',
            executable='spawner',
            arguments=['joint_state_broadcaster'],
            output='screen'
        ),
        
        # Navigation2 (自主导航)
        IncludeLaunchDescription(
            PythonLaunchDescriptionSource([
                FindPackageShare('nav2_bringup'),
                '/launch/navigation_launch.py'
            ]),
            launch_arguments={
                'use_sim_time': use_sim_time,
                'params_file': PathJoinSubstitution([
                    FindPackageShare('robot_bringup'),
                    'config', 'nav2_params.yaml'
                ])
            }.items()
        ),
        
        # RViz2 可视化
        Node(
            package='rviz2',
            executable='rviz2',
            name='rviz2',
            arguments=['-d', PathJoinSubstitution([
                FindPackageShare('robot_bringup'),
                'rviz', 'navigation.rviz'
            ])],
            condition=IfCondition(use_rviz),
            parameters=[{'use_sim_time': use_sim_time}],
            output='screen'
        ),
        
        # CAN总线监控节点（暂未实现）
        # Node(
        #     package='robot_hardware',
        #     executable='can_monitor',
        #     name='can_monitor',
        #     output='screen',
        #     parameters=[{
        #         'can_interface': 'vcan0',  # 虚拟CAN
        #         'use_sim_time': use_sim_time
        #     }]
        # ),
    ])


cmake_minimum_required(VERSION 3.8)
project(robot_description)

if(CMAKE_COMPILER_IS_GNUCXX OR CMAKE_CXX_COMPILER_ID MATCHES "Clang")
  add_compile_options(-Wall -Wextra -Wpedantic)
endif()

find_package(ament_cmake REQUIRED)

# 安装URDF文件
install(DIRECTORY
  urdf
  meshes
  worlds
  DESTINATION share/${PROJECT_NAME}
)

ament_package()


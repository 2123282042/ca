# cmake_minimum_required(VERSION 3.0.2)
# project(base)

# add_compile_options(-std=c++17)

# # 添加依赖项
# find_package(catkin REQUIRED COMPONENTS
#   roscpp
#   rospy
#   std_msgs
#   pcl_ros
# )

# catkin_install_python(PROGRAMS
#   scripts/barcode_detection_node.py
#   scripts/video_processor_node.py
#   scripts/Cloud_Map.py
#   scripts/QR_code.py
#   scripts/jiguangbi.py
#   DESTINATION ${CATKIN_PACKAGE_BIN_DESTINATION}/scripts
# )





# # 添加自定义消息文件
# add_message_files(
#   FILES
#   set_position.msg
#   cloud_date.msg
#   avoidant_date.msg
# )

# add_service_files(
#   FILES
#   gan.srv
# )

# # 生成消息
# generate_messages(
#   DEPENDENCIES
#   std_msgs
# )



# # 包含目录
# include_directories(
#   include
#   ${catkin_INCLUDE_DIRS}
# )

# # 确保文件能执行
# catkin_package(
#   CATKIN_DEPENDS message_runtime
#   CATKIN_DEPENDS roscpp mavros_msgs std_msgs geometry_msgs
#   CATKIN_DEPENDS rospy std_msgs sensor_msgs cv_bridge
# )



# # Work
# add_executable(offboard src/WORK/INoffboard.cpp)
# add_dependencies(offboard ${${PROJECT_NAME}_EXPORTED_TARGETS} ${catkin_EXPORTED_TARGETS})
# target_link_libraries(offboard ${catkin_LIBRARIES})

# add_executable(state src/TEST/Look_State.cpp)
# add_dependencies(state ${${PROJECT_NAME}_EXPORTED_TARGETS} ${catkin_EXPORTED_TARGETS})
# target_link_libraries(state ${catkin_LIBRARIES})

# add_executable(fix_path src/WORK/Fix_Path.cpp)
# add_dependencies(fix_path ${${PROJECT_NAME}_EXPORTED_TARGETS} ${catkin_EXPORTED_TARGETS})
# target_link_libraries(fix_path ${catkin_LIBRARIES})

# add_executable(test1 src/WORK/Test.cpp)
# add_dependencies(test1 ${${PROJECT_NAME}_EXPORTED_TARGETS} ${catkin_EXPORTED_TARGETS})
# target_link_libraries(test1 ${catkin_LIBRARIES})

# add_executable(unlock src/WORK/Unlock.cpp)
# target_link_libraries(unlock ${catkin_LIBRARIES})

# add_executable(send_cloud src/APP/Send_Cloud.cpp)
# target_link_libraries(send_cloud ${catkin_LIBRARIES})
# add_dependencies(send_cloud ${${PROJECT_NAME}_EXPORTED_TARGETS} ${catkin_EXPORTED_TARGETS})

# add_executable(avoid1 src/APP/Avoid_V1.cpp)
# target_link_libraries(avoid1 ${catkin_LIBRARIES})
# add_dependencies(avoid1 ${${PROJECT_NAME}_EXPORTED_TARGETS} ${catkin_EXPORTED_TARGETS})

# add_executable(g2021 src/WORK/g2021.cpp)
# add_dependencies(g2021 ${${PROJECT_NAME}_EXPORTED_TARGETS} ${catkin_EXPORTED_TARGETS})
# target_link_libraries(g2021 ${catkin_LIBRARIES})

cmake_minimum_required(VERSION 3.0.2)
project(base)

# 启用 C++17 标准
add_compile_options(-std=c++17)

# ========== 查找依赖包 ==========
find_package(catkin REQUIRED COMPONENTS
  roscpp
  rospy
  std_msgs
  geometry_msgs
  mavros_msgs
  sensor_msgs
  cv_bridge
  pcl_ros
  pcl_conversions
  tf
  message_generation   # 必须有，用于生成自定义的消息
)

# ========== 添加消息文件 ==========
add_message_files(
  FILES
  set_position.msg
  cloud_date.msg
  avoidant_date.msg
)

# ========== 添加服务文件 ==========
add_service_files(
  FILES
  gan.srv
)

# ========== 生成消息 ==========
generate_messages(
  DEPENDENCIES
  std_msgs
  geometry_msgs
)

# ========== catkin 包配置 ==========
catkin_package(
  INCLUDE_DIRS include  # 导出头文件目录
  CATKIN_DEPENDS 
    roscpp 
    rospy 
    std_msgs 
    geometry_msgs
    mavros_msgs 
    sensor_msgs
    cv_bridge
    message_runtime  # 运行时依赖
)

# ========== 包含头文件目录 ==========
include_directories(
  include  # 你的自定义头文件在这里
  ${catkin_INCLUDE_DIRS}
)

# ========== Python 脚本安装 ==========
catkin_install_python(PROGRAMS
  scripts/barcode_detection_node.py
  scripts/video_processor_node.py
  scripts/Cloud_Map.py
  scripts/QR_code.py
  scripts/jiguangbi.py
  scripts/green_detect.py
  scripts/tiaoxingma.py

  DESTINATION ${CATKIN_PACKAGE_BIN_DESTINATION}
)

# ========== 编译可执行文件 ==========
# 1. offboard 节点
add_executable(offboard src/WORK/INoffboard.cpp)
add_dependencies(offboard ${${PROJECT_NAME}_EXPORTED_TARGETS} ${catkin_EXPORTED_TARGETS})
target_link_libraries(offboard ${catkin_LIBRARIES})

# 2. state 节点
add_executable(state src/TEST/Look_State.cpp)
add_dependencies(state ${${PROJECT_NAME}_EXPORTED_TARGETS} ${catkin_EXPORTED_TARGETS})
target_link_libraries(state ${catkin_LIBRARIES})

# 3. fix_path 节点
add_executable(fix_path src/WORK/Fix_Path.cpp)
add_dependencies(fix_path ${${PROJECT_NAME}_EXPORTED_TARGETS} ${catkin_EXPORTED_TARGETS})
target_link_libraries(fix_path ${catkin_LIBRARIES})

# 4. test1 节点
add_executable(test1 src/WORK/Test.cpp)
add_dependencies(test1 ${${PROJECT_NAME}_EXPORTED_TARGETS} ${catkin_EXPORTED_TARGETS})
target_link_libraries(test1 ${catkin_LIBRARIES})

# 5. unlock 节点
add_executable(unlock src/WORK/Unlock.cpp)
add_dependencies(unlock ${${PROJECT_NAME}_EXPORTED_TARGETS} ${catkin_EXPORTED_TARGETS})
target_link_libraries(unlock ${catkin_LIBRARIES})

# 6. send_cloud 节点
add_executable(send_cloud src/APP/Send_Cloud.cpp)
add_dependencies(send_cloud ${${PROJECT_NAME}_EXPORTED_TARGETS} ${catkin_EXPORTED_TARGETS})
target_link_libraries(send_cloud ${catkin_LIBRARIES})

# 7. avoid1 节点
add_executable(avoid1 src/APP/Avoid_V1.cpp)
add_dependencies(avoid1 ${${PROJECT_NAME}_EXPORTED_TARGETS} ${catkin_EXPORTED_TARGETS})
target_link_libraries(avoid1 ${catkin_LIBRARIES})

# 8. g2021 节点
add_executable(g2021 src/WORK/g2021.cpp)
add_dependencies(g2021 ${${PROJECT_NAME}_EXPORTED_TARGETS} ${catkin_EXPORTED_TARGETS})
target_link_libraries(g2021 ${catkin_LIBRARIES})

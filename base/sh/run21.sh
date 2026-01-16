
#!/bin/bash
# 启动 PX4 仿真环境
#gnome-terminal -- roslaunch px4 mavros_posix_sitl.launch

# 等待 5 秒
#sleep 5

# 启动 offboard 节点
gnome-terminal -- roslaunch base init.launch

# 等待 5 秒
sleep 5

# 解锁无人机
gnome-terminal -- roslaunch base base.launch

# 等待 5 秒
sleep 5

# 启动目标检测节点
gnome-terminal -- roslaunch base cloud.launch

# 等待 5 秒
sleep 2

# 启动飞行控制节点
gnome-terminal -- rosrun base video_processor_node.py

sleep 2

gnome-terminal -- rosrun base jiguangbi.py

sleep 150
gnome-terminal -- rosrun base QR_code.py


#scripts






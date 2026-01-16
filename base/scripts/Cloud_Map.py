#!/usr/bin/env python3
# -*- coding: utf-8 -*-

import rospy
from base.msg import cloud_date
import matplotlib.pyplot as plt
from geometry_msgs.msg import PoseStamped



'''.......................................................................'''
node_name = 'cloud_map'
get_cloud_name = 'cloud_start'
get_cloud_close_name = 'cloud_close'

x_min = rospy.get_param('yaml_x_min',0.003)  
x_max = rospy.get_param('yaml_x_max', 0)
y_min = rospy.get_param('yaml_y_min', 0)
y_max = rospy.get_param('yaml_y_max', 0)

while x_min == 0.003:
    rospy.sleep(1)

# print('x_min : ', x_min)

'''.......................................................................'''
rospy.init_node(node_name, anonymous=True)

positions = []
positions_close = []
local_position = []
aim_position = []

plt.xlabel('X')
plt.ylabel('Y')

plt.title('Point Cloud Visualization')


def Cloud_CallBack(data):
    global positions
    positions.append((data.x, data.y))

def Cloud_Close_CallBack(data):
    global positions_close
    positions_close.append((data.x, data.y))


def Local_CallBack(data):
    global local_position
    local_position.append((data.pose.position.x, data.pose.position.y))

def Aim_CallBack(data):
    global aim_position
    aim_position.append((data.pose.position.x, data.pose.position.y))


def Update_Plot():
    plt.clf()

    plt.xlim(x_min, x_max)
    plt.ylim(y_min, y_max)
    plt.grid(True)

    if positions and local_position and aim_position and positions_close:  
        x, y = zip(*positions)  
        x1, y1 = zip(*local_position)
        x2, y2 = zip(*aim_position)
        x3, y3 = zip(*positions_close)
        plt.plot(x, y, color='green', marker='o', linestyle='None', markersize = 1)  
        plt.plot(x1, y1, color='b', marker='o')  
        plt.plot(x3, y3, color='red', marker='o')  
        plt.plot(x2, y2, color='b', marker='+')  
        plt.pause(0.1)  


rospy.Subscriber(get_cloud_name, cloud_date, Cloud_CallBack)
rospy.Subscriber(get_cloud_close_name, cloud_date, Cloud_Close_CallBack)
rospy.Subscriber("mavros/local_position/pose", PoseStamped, Local_CallBack)
rospy.Subscriber("mavros/setpoint_position/local", PoseStamped, Aim_CallBack)

plt.ion()
plt.show()  

while not rospy.is_shutdown():
 
    Update_Plot()  
    positions = []
    local_position = []
    aim_position = []
    positions_close = []
    




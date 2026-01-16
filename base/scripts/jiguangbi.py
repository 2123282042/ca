#!/usr/bin/env python
# -*- coding:utf-8 -*-

import rospy
import threading
from std_msgs.msg import Bool

# 尝试导入 RPi.GPIO，如果失败则使用模拟模式
try:
    import RPi.GPIO as GPIO
    SIMULATION_MODE = False
    rospy.loginfo("实飞模式：使用真实GPIO")
except ImportError:
    # 仿真模式：创建一个模拟的GPIO类
    class FakeGPIO:
        BCM = 'BCM'
        OUT = 'OUT'
        HIGH = True
        LOW = False
        
        @staticmethod
        def setmode(mode):
            rospy.loginfo("[仿真] GPIO.setmode({})".format(mode))
        
        @staticmethod
        def setup(pin, mode):
            rospy.loginfo("[仿真] GPIO.setup(pin={}, mode={})".format(pin, mode))
        
        @staticmethod
        def output(pin, state):
            state_str = "HIGH" if state else "LOW"
            rospy.loginfo("[仿真] GPIO.output(pin={}, state={})".format(pin, state_str))
        
        @staticmethod
        def cleanup(pin=None):
            rospy.loginfo("[仿真] GPIO.cleanup()")
    
    GPIO = FakeGPIO()
    SIMULATION_MODE = True
    rospy.loginfo("仿真模式：使用模拟GPIO")

# GPIO 设置
LaserGPIO = 17  # 激光笔 GPIO 口
lock = threading.Lock()  # 线程锁，防止并发问题
is_setup_done = False    # 标记初始化是否成功

def setup():
    """初始化 GPIO"""
    global is_setup_done
    try:
        GPIO.setmode(GPIO.BCM)
        GPIO.setup(LaserGPIO, GPIO.OUT)
        GPIO.output(LaserGPIO, GPIO.LOW)  # 初始状态关闭激光
        is_setup_done = True # 标记配置完成
        
        if SIMULATION_MODE:
            rospy.loginfo("=" * 60)
            rospy.loginfo("激光笔节点已启动（仿真模式）")
            rospy.loginfo("GPIO引脚: {} (模拟)".format(LaserGPIO))
            rospy.loginfo("=" * 60)
        else:
            rospy.loginfo("=" * 60)
            rospy.loginfo("激光笔节点已启动（实飞模式）")
            rospy.loginfo("GPIO引脚: {}".format(LaserGPIO))
            rospy.loginfo("=" * 60)
    except Exception as e:
        rospy.logerr("GPIO 初始化失败: {}".format(e))

def turn_off_laser():
    """关闭激光"""
    with lock:
        if is_setup_done:
            GPIO.output(LaserGPIO, GPIO.LOW)
            rospy.loginfo("激光关闭")

def turn_on_laser():
    """点亮激光 0.5 秒"""
    with lock:
        if is_setup_done:
            GPIO.output(LaserGPIO, GPIO.HIGH)
            rospy.loginfo("激光点亮 0.5 秒")
            threading.Timer(0.5, turn_off_laser).start()  # 0.5 秒后熄灭

def jlight_callback(msg):
    """订阅 jiguangbi 话题并控制激光"""
    if msg.data:  # jiguangbi 为 True 时点亮激光
        rospy.loginfo("收到激光开启命令")
        turn_on_laser()
    else:
        rospy.loginfo("收到激光关闭命令")
        turn_off_laser()

def destroy():
    """清理 GPIO"""
    global is_setup_done
    rospy.loginfo("正在清理GPIO...")
    try:
        if is_setup_done: # 仅在初始化成功后尝试输出 LOW
            GPIO.output(LaserGPIO, GPIO.LOW)
        if not SIMULATION_MODE:
            GPIO.cleanup() # 释放资源
    except RuntimeError as e:
        # 即使 setup 未完成，也不要让清理过程报错
        rospy.logwarn("清理 GPIO 时跳过未初始化的引脚: {}".format(e))
    finally:
        is_setup_done = False
    rospy.loginfo("GPIO清理完成")

if __name__ == '__main__':
    try:
        # 初始化 ROS 节点
        rospy.init_node('jiguangbi_node', anonymous=True)
        
        # 初始化 GPIO
        setup()
        
        # 订阅 jiguangbi 话题
        rospy.Subscriber('/jiguangbi', Bool, jlight_callback)
        
        rospy.loginfo("等待激光控制命令...")
        rospy.spin()  # 进入 ROS 事件循环
        
    except rospy.ROSInterruptException:
        rospy.loginfo("节点被中断")
    except KeyboardInterrupt:
        rospy.loginfo("收到键盘中断信号")
    finally:
        destroy() # 无论如何都会尝试清理

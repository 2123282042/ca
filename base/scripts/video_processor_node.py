#!/usr/bin/env python
# -*- coding: utf-8 -*-

import rospy
import cv2
import numpy as np
from std_msgs.msg import Bool
from sensor_msgs.msg import Image
from cv_bridge import CvBridge, CvBridgeError

class VideoProcessorNode:
    def __init__(self):
        # 初始化 ROS 节点
        rospy.init_node('video_processor_node', anonymous=True)

        # 创建发布者
        self.image_pub = rospy.Publisher('/processed_image', Image, queue_size=10)
        self.recognition_pub = rospy.Publisher('/recognition_result', Bool, queue_size=10)

        # 初始化 CvBridge
        self.bridge = CvBridge()
        
        # 当前帧（用于ROS订阅模式）
        self.current_frame = None
        
        # 日志控制
        self.frame_count = 0
        self.log_interval = 15  # 30Hz下，15帧约0.5秒，即1秒2次
        
        # 获取运行模式参数：'simulation' 或 'real'
        self.mode = rospy.get_param('~mode', 'simulation')
        rospy.loginfo("运行模式: {}".format(self.mode))
        
        if self.mode == 'simulation':
            # 仿真模式：订阅ROS图像话题
            image_topic = rospy.get_param('~image_topic', '/iris/usb_cam/image_raw')
            rospy.loginfo("订阅图像话题: {}".format(image_topic))
            self.image_sub = rospy.Subscriber(image_topic, Image, self.image_callback)
            self.cap = None
        else:
            # 实飞模式：使用物理摄像头
            camera_index = rospy.get_param('~camera_index', 0)
            rospy.loginfo("打开摄像头索引: {}".format(camera_index))
            self.cap = cv2.VideoCapture(camera_index)
            
            if not self.cap.isOpened():
                rospy.logerr("无法打开摄像头")
                rospy.signal_shutdown("无法打开摄像头")
                return
            
            rospy.loginfo("摄像头已成功打开")

    def image_callback(self, msg):
        """ROS图像话题回调函数（仿真模式）"""
        try:
            self.current_frame = self.bridge.imgmsg_to_cv2(msg, "bgr8")
        except CvBridgeError as e:
            rospy.logerr("CvBridge 错误: {}".format(e))

    def process_image(self, img):
        """处理图像并发布结果"""
        try:
            self.frame_count += 1
            
            # 获取图像尺寸
            height, width, _ = img.shape
            
            # 裁剪中心区域（5%）
            crop_height = int(height * 0.05)
            crop_width = int(width * 0.05)
            start_y = (height - crop_height) // 2
            start_x = (width - crop_width) // 2
            img_cropped = img[start_y:start_y+crop_height, start_x:start_x+crop_width]

            # 调整大小
            img_resized = cv2.resize(img_cropped, (320, 240))

            # 绿色HSV范围
            lower_green = np.array([32, 80, 80])
            upper_green = np.array([85, 255, 255])

            # 转换到HSV并创建掩码
            imghsv = cv2.cvtColor(img_resized, cv2.COLOR_BGR2HSV)
            mask = cv2.inRange(imghsv, lower_green, upper_green)

            # 计算绿色占比
            green_area = cv2.countNonZero(mask)
            total_area = img_resized.shape[0] * img_resized.shape[1]
            green_ratio = float(green_area) / float(total_area)
            
            # 每15帧输出一次日志（约0.5秒，即1秒2次）
            if self.frame_count % self.log_interval == 0:
                rospy.loginfo("Green Ratio: {:.2f}%".format(green_ratio * 100))

            # 识别判断
            if green_ratio > 0.78:
                if self.frame_count % self.log_interval == 0:
                    rospy.loginfo("识别成功!")
                self.recognition_pub.publish(True)
            else:
                self.recognition_pub.publish(False)

            # 在原图上绘制信息（用于调试）
            display_img = img.copy()
            cv2.putText(display_img, "Green: {:.1f}%".format(green_ratio * 100), 
                       (10, 30), cv2.FONT_HERSHEY_SIMPLEX, 1, (0, 255, 0), 2)
            
            # 发布处理后的图像
            ros_image = self.bridge.cv2_to_imgmsg(display_img, "bgr8")
            self.image_pub.publish(ros_image)

        except CvBridgeError as e:
            rospy.logerr("CvBridge 错误: {}".format(e))
        except Exception as e:
            rospy.logerr("处理图像时出错: {}".format(e))

    def run(self):
        """主循环"""
        rospy.loginfo("Video Processing Node Started")
        
        if self.mode == 'simulation':
            # 仿真模式：等待ROS消息
            rate = rospy.Rate(30)  # 30 Hz
            while not rospy.is_shutdown():
                if self.current_frame is not None:
                    self.process_image(self.current_frame)
                else:
                    rospy.logwarn_throttle(2.0, "等待图像数据...")
                rate.sleep()
        else:
            # 实飞模式：从摄像头读取
            while not rospy.is_shutdown():
                ret, frame = self.cap.read()
                
                if not ret:
                    rospy.logwarn("无法获取摄像头图像")
                    continue
                
                self.process_image(frame)
                
                # 本地显示（可选）
                cv2.imshow("Camera Feed", frame)
                if cv2.waitKey(1) & 0xFF == 27:  # ESC退出
                    break
            
            # 释放资源
            self.cap.release()
            cv2.destroyAllWindows()

if __name__ == "__main__":
    try:
        node = VideoProcessorNode()
        node.run()
    except rospy.ROSInterruptException:
        pass
    except KeyboardInterrupt:
        rospy.loginfo("节点已停止")

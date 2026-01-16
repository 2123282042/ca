#!/usr/bin/env python
# -*- coding: utf-8 -*-
import rospy
import cv2
import numpy as np
from pyzbar.pyzbar import decode  # 使用 pyzbar 代替 pyzxing
from std_msgs.msg import String, Float32MultiArray
from cv_bridge import CvBridge
import re  # 引入正则表达式模块

class BarcodeDetectionNode:
    def __init__(self):
        rospy.init_node('barcode_detection_node', anonymous=True)

        # 视频文件路径 (可以修改为摄像头或者视频文件)
        self.video_path = 1 # 摄像头索引，0 为默认摄像头

        # ROS Publisher，用于发布条形码解码信息
        self.barcode_pub = rospy.Publisher('/barcode_data', Float32MultiArray, queue_size=10)

        # ROS Bridge (用于将 OpenCV 图像转为 ROS 消息)
        self.bridge = CvBridge()

        # 打开视频文件
        self.cap = cv2.VideoCapture(self.video_path)
        self.cap.set(cv2.CAP_PROP_AUTO_EXPOSURE, 0.25)  # 0.25 代表手动模式
        self.cap.set(cv2.CAP_PROP_EXPOSURE, -2)  # 负数表示较高的曝光度（值因摄像头而异）

        self.cap.set(cv2.CAP_PROP_FRAME_WIDTH, 1920)
        self.cap.set(cv2.CAP_PROP_FRAME_HEIGHT, 1080)
        if not self.cap.isOpened():
            rospy.logerr("无法打开视频文件: %s", self.video_path)
            rospy.signal_shutdown("无法打开视频文件")

        # 帧跳过参数 (每隔多少帧处理一次)
        self.frame_skip = 10  # 可以调整此值以提高性能
        self.frame_count = 0  # 记录帧数

    def barcode_data_to_coordinates(self, barcode_data):
        """
        将条形码数据转换为 x, y, z 坐标。
        假设条形码数据是一个数字字符串，使用其进行简单的映射。
        :param barcode_data: 解码得到的条形码数据
        :return: (x, y, z) 坐标
        """
        try:
            # 将条形码数据转为数字
            barcode_value = float(barcode_data)
            
            # 假设数字按某种规则映射到坐标 (此处仅为示例，可按实际需求修改)
            x = barcode_value * 1  # 映射到 x 坐标
            y = barcode_value * 1  # 映射到 y 坐标
            z = 1.5  # 映射到 z 坐标

            return x, y, z

        except ValueError:
            rospy.logwarn("条形码数据无法转换为数字")
            return None, None, None  # 返回无效坐标

    def process_video(self):
        while not rospy.is_shutdown():
            ret, frame = self.cap.read()
            if not ret:
                rospy.logwarn("无法读取视频帧，视频结束或文件损坏")
                break

            self.frame_count += 1

            # 每隔一定的帧数进行解码
            if self.frame_count % self.frame_skip == 0:
                # 获取图像的尺寸
                height, width, _ = frame.shape

                # 计算中央 50% 区域的坐标
                crop_x1 = int(width * 0.25)  # 左边裁剪位置 (占图像宽度的 25%)
                crop_y1 = int(height * 0.25)  # 上边裁剪位置 (占图像高度的 25%)
                crop_x2 = int(width * 0.75)   # 右边裁剪位置 (占图像宽度的 75%)
                crop_y2 = int(height * 0.75)  # 下边裁剪位置 (占图像高度的 75%)

                # 裁剪图像，保留中央 50% 区域
                cropped_frame = frame[crop_y1:crop_y2, crop_x1:crop_x2]

                # 放大图像 (例如放大 1.5 倍)
                scale_factor = 1.5
                resized_frame = cv2.resize(cropped_frame, None, fx=scale_factor, fy=scale_factor, interpolation=cv2.INTER_LINEAR)
                
                # 图像预处理: 转为灰度图像,直方图均衡化
                gray = cv2.cvtColor(resized_frame, cv2.COLOR_BGR2GRAY)

                gray = cv2.equalizeHist(gray)

                # 去噪处理: 高斯模糊
                gray = cv2.GaussianBlur(gray, (5, 5), 0)

                # 使用 Otsu 方法进行二值化 (提高条形码检测准确性)
                _, thresh = cv2.threshold(gray, 0, 255, cv2.THRESH_BINARY + cv2.THRESH_OTSU)

                # 也可以使用中值滤波进一步去噪
                thresh = cv2.medianBlur(thresh, 5)

                # 使用 pyzbar 进行条形码解码
                decoded_objects = decode(resized_frame)

                # 如果有解码结果，打印解码结果并发布
                if decoded_objects:
                    rospy.loginfo("发现 %d 个条形码", len(decoded_objects))
                    for obj in decoded_objects:
                        barcode_data = obj.data.decode('utf-8')  # 解码为字符串

                        # 获取第一个不为0的数字后的内容
                        match = re.search(r'[1-9]', barcode_data)  # 查找第一个不为0的数字
                        if match:
                            first_non_zero_number_index = match.start()  # 获取第一个不为0数字的索引
                            barcode_data = barcode_data[first_non_zero_number_index:]  # 截取从该数字开始到结束的内容
                        else:
                            barcode_data = ''  # 如果没有找到非零数字，返回空字符串

                        # 将条形码数据转换为坐标
                        x, y, z = self.barcode_data_to_coordinates(barcode_data)

                        if x is not None and y is not None and z is not None:
                            # 发布坐标和条形码数字
                            barcode_msg = Float32MultiArray()
                            barcode_msg.data = [x, y, z, ]  # 发布 x, y, z 坐标和条形码数据
                            self.barcode_pub.publish(barcode_msg)
                            rospy.loginfo("发布的条形码信息: x=%f, y=%f, z=%f", x, y, z)

                        # 在帧上绘制条形码位置（可选）
                        if obj.polygon:
                            points = obj.polygon
                            if len(points) == 4:
                                pts = [(int(point.x), int(point.y)) for point in points]
                                cv2.polylines(resized_frame, [np.array(pts)], isClosed=True, color=(0, 255, 0), thickness=2)

                else:
                    rospy.loginfo("未检测到条形码")

                # 可选：显示放大后的图像
                cv2.imshow("Resized Video Frame", resized_frame)

            # 按 'esc' 键退出 (这里可以根据需要删除)
            if cv2.waitKey(1) & 0xFF == 27:
                break

        # 释放资源
        self.cap.release()
        cv2.destroyAllWindows()

    def start(self):
        try:
            self.process_video()
        except rospy.ROSInterruptException:
            rospy.logerr("ROS 中断异常，节点停止")

if __name__ == '__main__':
    try:
        node = BarcodeDetectionNode()
        node.start()
    except rospy.ROSInterruptException:
        pass

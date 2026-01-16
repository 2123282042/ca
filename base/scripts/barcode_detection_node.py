#!/usr/bin/env python
# -*- coding: utf-8 -*- 

import cv2
import numpy as np
import rospy
import os
from std_msgs.msg import Float32MultiArray

# 全局变量
templates = []  # 存储所有模板
camera_info = None
camera_width = 640  # 默认分辨率宽度
camera_height = 480  # 默认分辨率高度

# 手动设置相机内参
fx = 500  # 焦距 fx (单位: 像素)
fy = 500  # 焦距 fy (单位: 像素)
cx = 320  # 主点 cx (单位: 像素，通常是图像宽度的一半)
cy = 240  # 主点 cy (单位: 像素，通常是图像高度的一半)

# 手动设置世界坐标偏移量（世界坐标原点）
world_offset = np.array([0.1, 2.0, 0])  # 世界坐标偏移量 (X, Y, Z)

# 将像素坐标转换为实际坐标
def pixel_to_camera(u, v, Z):
    global fx, fy, cx, cy

    # 计算相机坐标系中的三维坐标
    X_c = (u - cx) * Z / fx
    Y_c = (v - cy) * Z / fy
    Z_c = Z

    rospy.loginfo("Pixel to Camera: u=%f, v=%f, Z=%f => X_c=%f, Y_c=%f, Z_c=%f" % (u, v, Z, X_c, Y_c, Z_c))

    return np.array([X_c, Y_c, Z_c])

# 加载模板图像
def load_templates(template_folder):
    global templates
    templates = []

    # 获取文件夹中所有图片文件
    for filename in os.listdir(template_folder):
        if filename.endswith(".png") or filename.endswith(".jpg"):
            template_path = os.path.join(template_folder, filename)
            template = cv2.imread(template_path, cv2.IMREAD_GRAYSCALE)
            if template is not None:
                templates.append(template)
            else:
                rospy.logwarn("Failed to load template: %s" % template_path)

    if not templates:
        rospy.logerr("No templates found in the specified folder.")
        return False

    rospy.loginfo("Loaded %d templates." % len(templates))
    return True

# 模板匹配过程
def process_image(frame):
    global templates

    if len(templates) == 0:
        rospy.logwarn("No templates loaded.")
        return None

    # 将输入图像转换为灰度图
    gray_frame = cv2.cvtColor(frame, cv2.COLOR_BGR2GRAY)

    best_coords = None
    best_match_value = 0.0
    best_template = None
    best_top_left = None

    # 对每一个模板执行模板匹配
    for template in templates:
        # 执行模板匹配
        result = cv2.matchTemplate(gray_frame, template, cv2.TM_CCOEFF_NORMED)
        min_val, max_val, min_loc, max_loc = cv2.minMaxLoc(result)
        rospy.loginfo("Max match value: %f" % max_val)

        if max_val > best_match_value:
            best_match_value = max_val
            best_coords = (max_loc[0] + template.shape[1] / 2, max_loc[1] + template.shape[0] / 2)
            best_template = template
            best_top_left = max_loc

    if best_coords is not None and best_match_value > 0.4:
        # 在图像上绘制矩形框
        h, w = best_template.shape[:2]
        bottom_right = (best_top_left[0] + w, best_top_left[1] + h)
        cv2.rectangle(frame, best_top_left, bottom_right, (0, 255, 0), 2)  # 绿色框，2像素线宽

        # 假设一个深度值 Z（单位：米）
        Z = 1.5  # 假设深度为 1.5 米，实际应用中可以从深度传感器获取

        # 将像素坐标转换为实际坐标
        actual_coords = pixel_to_camera(best_coords[0], best_coords[1], Z)

        if actual_coords is not None:
            # 将实际坐标与世界坐标偏移量相加
            world_coords = actual_coords + world_offset  # 加上偏移量，得到世界坐标

            # 在图像上标出坐标
            text = "World Coords: x: %.2f, y: %.2f, z: %.2f" % (world_coords[0], world_coords[1], world_coords[2])
            font = cv2.FONT_HERSHEY_SIMPLEX
            cv2.putText(frame, text, (best_top_left[0], best_top_left[1] - 10), font, 0.5, (0, 255, 0), 2)

            rospy.loginfo("World Coordinates: x=%f, y=%f, z=%f" % (world_coords[0], world_coords[1], world_coords[2]))
            return world_coords
        else:
            rospy.logwarn("Failed to convert pixel coordinates to actual coordinates.")
            return None
    else:
        rospy.logwarn("Template match failed or match value too low.")
        return None

# 相机初始化
def initialize_camera():
    # 打开树莓派摄像头
    cap = cv2.VideoCapture(0)  # 使用树莓派相机
    if not cap.isOpened():
        rospy.logerr("Error: Could not open camera.")
        return None

    # 设置相机分辨率（根据需要调整）
    cap.set(cv2.CAP_PROP_FRAME_WIDTH, camera_width)
    cap.set(cv2.CAP_PROP_FRAME_HEIGHT, camera_height)

    return cap

# ROS 发布坐标
def publish_coords(coords):
    pub = rospy.Publisher('/template_center', Float32MultiArray, queue_size=10)
    barcode_msg = Float32MultiArray()
    barcode_msg.data = coords
    pub.publish(barcode_msg)

# 主函数
def main():
    rospy.init_node('template_matching_node', anonymous=True)

     # 原来的代码：载入模板文件夹（假设模板文件夹路径）
    # template_folder = '/home/ubuntu/catkin_ws/src/base/scripts/Image'
    
    # 改成相对路径：
    import os
    script_dir = os.path.dirname(os.path.abspath(__file__))
    template_folder = os.path.join(script_dir, 'Image')
    
    if not load_templates(template_folder):
        rospy.logerr("无法加载模板文件夹")
        return

    # 初始化相机
    cap = initialize_camera()
    if cap is None:
        return

    # 设定频率
    rate = rospy.Rate(20)  # 30Hz

    # 记录开始发布坐标的时间
    start_time = rospy.Time.now()
    publish_duration = rospy.Duration(10)  # 发布2秒钟坐标

    while not rospy.is_shutdown():
        # 捕获当前帧
        ret, frame = cap.read()
        if not ret:
            rospy.logwarn("Failed to capture frame from camera.")
            break

        # 处理图像并获取模板匹配坐标
        coords = process_image(frame)

        if coords is not None:
            # 发布坐标信息到 ROS 话题
            publish_coords(coords)
            rospy.loginfo("Template detected, continuing to publish coordinates.")

        # 显示实时图像和匹配结果
        cv2.imshow("Template Matching", frame)

        # 按下 esc 键退出
        if cv2.waitKey(1) & 0xFF == 27:
            break

        # 判断是否已经发布足够的时间，若发布了2秒钟就退出
        if rospy.Time.now() - start_time > publish_duration:
            rospy.loginfo("Published coordinates for 2 seconds, shutting down.")
            break

        rate.sleep()

    # 释放相机资源
    cap.release()
    cv2.destroyAllWindows()

if __name__ == '__main__':
    try:
        main()
    except rospy.ROSInterruptException:
        pass

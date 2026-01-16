#!/usr/bin/env python3
# -*- coding: utf-8 -*-

import rospy
import cv2
import numpy as np
from std_msgs.msg import Bool

# 全局变量控制状态：初始为开启 
is_active = True

def trigger_callback(msg):
    global is_active
    # 如果收到 True (表示开始扫码任务)，则关闭下视识别
    if msg.data == True:
        is_active = False

def main():
    global is_active
    rospy.init_node("green_detect_node")
    
    # 订阅切换信号
    rospy.Subscriber('/start_barcode', Bool, trigger_callback)
    pub = rospy.Publisher("/recognition_result", Bool, queue_size=10)

    # 摄像头初始化
    camera_index = 2
    cap = cv2.VideoCapture(camera_index)
    
    if not cap.isOpened():
        rospy.logerr("camera打开失败")
        return

    rate = rospy.Rate(10)

    # --- 逻辑完全保留 ---
    green_ranges = [
        ((23, 43, 46), (85, 255, 255)),
        ((36, 29, 0), (81, 255, 255)),
        ((75, 141, 130), (180, 255, 255))
    ]

    while not rospy.is_shutdown():
        # 如果处于激活状态，正常执行识别逻辑
        if is_active and cap is not None:
            ret, frame = cap.read()
            if not ret:
                rospy.logwarn("读取摄像头失败")
                continue

            # ---------------- 识别逻辑开始 ----------------
            h, w, _ = frame.shape
            box_w = int(w * 0.2)
            box_h = int(h * 0.2)
            x1 = w // 2 - box_w // 2
            y1 = h // 2 - box_h // 2
            x2 = x1 + box_w
            y2 = y1 + box_h

            roi = frame[y1:y2, x1:x2]
            roi_blur = cv2.GaussianBlur(roi, (5, 5), 0)
            hsv = cv2.cvtColor(roi_blur, cv2.COLOR_BGR2HSV)

            mask = np.zeros_like(hsv[:, :, 0])
            for lower, upper in green_ranges:
                lower_np = np.array(lower, dtype=np.uint8)
                upper_np = np.array(upper, dtype=np.uint8)
                single_mask = cv2.inRange(hsv, lower_np, upper_np)
                mask = cv2.bitwise_or(mask, single_mask)

            kernel = np.ones((5, 5), np.uint8)
            mask = cv2.morphologyEx(mask, cv2.MORPH_OPEN, kernel)

            green_pixels = cv2.countNonZero(mask)
            box_area = box_w * box_h
            ratio = green_pixels / box_area if box_area != 0 else 0
            green_ok = ratio >= 0.4

            pub.publish(green_ok)
            
            # --- 关键修改：每隔 2 秒打印一次日志 ---
            rospy.loginfo_throttle(2, "ratio=%.2f result=%s" % (ratio, green_ok))

            color = (0, 255, 0) if green_ok else (0, 0, 255)
            cv2.rectangle(frame, (x1, y1), (x2, y2), color, 2)
            cv2.imshow("frame", frame)

            if cv2.waitKey(1) & 0xFF == ord('q'):
                break
            # ---------------- 识别逻辑结束 ----------------

        # 如果收到关闭信号且摄像头还在运行，则释放资源
        elif not is_active and cap is not None:
            cap.release()
            cv2.destroyAllWindows()
            cap = None
            rospy.loginfo("下视摄像头已关闭并释放硬件资源")

        rate.sleep()

    if cap is not None:
        cap.release()
        cv2.destroyAllWindows()

if __name__ == "__main__":
    main()
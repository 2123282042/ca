#!/usr/bin/env python3
# -*- coding: utf-8 -*-

import rospy
import cv2
import re
from std_msgs.msg import Float32MultiArray, Bool
from pyzbar.pyzbar import decode

# 全局变量控制开关
is_active = False 

def trigger_callback(msg):
    global is_active
    is_active = msg.data
    rospy.loginfo("收到开关信号: %s", is_active)

def main():
    global is_active
    rospy.init_node('barcode_detect_node')
    rospy.Subscriber('/start_barcode', Bool, trigger_callback)
    pub = rospy.Publisher('/barcode_data', Float32MultiArray, queue_size=10)
    
    rate = rospy.Rate(10)
    cap = None
    camera_index = 0 # 请确保这是你前置摄像头的正确索引

    while not rospy.is_shutdown():
        # 逻辑 1：激活且未打开硬件
        if is_active and cap is None:
            cap = cv2.VideoCapture(camera_index)
            cap.set(cv2.CAP_PROP_FOURCC, cv2.VideoWriter_fourcc('M', 'J', 'P', 'G'))
            cap.set(3, 640)
            cap.set(4, 480)
            if not cap.isOpened():
                rospy.logerr("无法打开前置摄像头")
                cap = None

        # 逻辑 2：识别与显示
        if is_active and cap is not None:
            ret, frame = cap.read()
            if ret:
                gray = cv2.cvtColor(frame, cv2.COLOR_BGR2GRAY)
                barcodes = decode(gray)
                for barcode in barcodes:
                    data_str = barcode.data.decode('utf-8')
                    nums = re.findall(r'\d+', data_str)
                    if nums:
                        val = float(nums[0])
                        msg = Float32MultiArray()
                        msg.data = [val]
                        pub.publish(msg)
                        rospy.loginfo_throttle(1, f"识别到 Barcode: {val}")
                
                # 显示图像窗口
                cv2.imshow("Barcode Preview", frame)
                cv2.waitKey(1)

        # 逻辑 3：关闭且硬件已占用时释放
        elif not is_active and cap is not None:
            cap.release()
            cv2.destroyAllWindows()
            cap = None

        rate.sleep()

    if cap is not None:
        cap.release()
        cv2.destroyAllWindows()

if __name__ == '__main__':
    main()
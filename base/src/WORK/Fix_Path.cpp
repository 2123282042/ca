#include "ros/ros.h"
#include <string>
#include <vector>
#include <cmath>
#include <iostream>
#include <functional>
#include <utility> // std::pair
#include "std_msgs/Float32MultiArray.h" // data
#include <boost/function.hpp>
#include <std_msgs/String.h>
#include <base/gan.h>

/******************************/

#include "base/SYS/MyROS.hpp"
#include "base/PTC/MyList.hpp"
#include "base/PTC/MyServer.hpp"
#include "base/PTC/MyTopic.hpp"
#include "base/set_position.h"

#include <geometry_msgs/PoseStamped.h>
#include <mavros_msgs/CommandBool.h>
#include <mavros_msgs/SetMode.h>
#include <mavros_msgs/State.h>

/******************/

#include "base/SYS/Some_define.hpp"
#include "base/APP/Position_Control.hpp"

#include <std_msgs/Bool.h>

using namespace std;

struct XY
{
    f64 x;
    f64 y;
    f64 z;
};
XY xyz_str;
/**************************变量声明 */
uint32_t small_step;
uint32_t step;
uint32_t step1;
uint32_t small_step1;
uint32_t small_step2;
uint32_t i;
bool A=true;
bool AA=true;
bool recognition_success = false;
bool QR = false;
bool XXX = true;
geometry_msgs::PoseStamped current_position;
mavros_msgs::State current_state;
ros::Rate* global_rate;
std_msgs::Bool j_light;

void recognitionCallback(const std_msgs::Bool::ConstPtr& msg)
{
    recognition_success = msg->data;
}

void stateCallback(const mavros_msgs::State::ConstPtr& msg)
{
    current_state = *msg;
}

void positionCallback(const geometry_msgs::PoseStamped::ConstPtr& msg) 
{
    current_position = *msg;
}


struct
{
    f32 x1 , y1;
}gan_init;

MYLIST mylist;


bool Get_gan(base::gan::Request &req , base::gan::Response &res)
{
    gan_init.x1 = req.x1;
    gan_init.y1 = req.y1;

    mylist.Send<f32>("x1" , gan_init.x1);
    mylist.Send<f32>("y1" , gan_init.y1);

    res.success = true;

    return true;
};


int main(int argc, char ** argv)
 {
    xyz_str.x = 0.55;
    xyz_str.y = 2.15;
    xyz_str.z = 1.5;
    MYROS myros(argc, argv, "fix_path5");
    MYTOPIC local_pos_pub_topic("mavros/setpoint_position/local", 10);
    MYTOPIC position_sub_topic("mavros/local_position/pose", 10);
    MYTOPIC state_sub_topic("mavros/state", 10);
    MYTOPIC green_topic("/recognition_result", 10);
    MYTOPIC jiguangbi("/jiguangbi" , 10);
    state_sub_topic.Get<mavros_msgs::State>(stateCallback);
    position_sub_topic.Get<geometry_msgs::PoseStamped>(positionCallback);
    green_topic.Get<std_msgs::Bool>(recognitionCallback);

    MYSERVER myServer("gan");
    myServer.Get<base::gan::Request , base::gan::Response>(Get_gan);

    POSITION_CONTROL position_control;
    mylist.Send<i32>("takeoff", 1);

    /***********************************************起飞 */
    ros::Rate rate(20.0);
    global_rate = &rate;

    position_control.Set_Z(xyz_str.z);
    while (position_control.Check_Z(xyz_str.z) == 0)
    {
        ros::spinOnce();
        ros::Duration(0.5).sleep();
    }

    position_control.Set_XY(xyz_str.x, xyz_str.y);
    while (position_control.Check_XY(xyz_str.x, xyz_str.y) == 0)
    {
        ros::spinOnce();
        ros::Duration(0.5).sleep();
    }

    step = 1;
    step1 = 1;
    small_step = 1;
    small_step1 = 1;
    small_step2 = 1;
    j_light.data = false;
    ros::Duration(10000000000000).sleep();
    MYTOPIC QR_code("/barcode_data",10);

std_msgs::Float32MultiArray Q_msg;

   auto barcodeCallback = [&](const std_msgs::Float32MultiArray::ConstPtr& msg)
{
    QR = true;
    Q_msg= *msg;

    double center_x = Q_msg.data[0];
    double center_y = Q_msg.data[1];
    double center_z = Q_msg.data[2];

    xyz_str.x = center_x;
    xyz_str.y = center_y;
    xyz_str.z = center_z;

    xyz_str.x = xyz_str.x/10;
    xyz_str.y = xyz_str.y/10;

    position_control.Set_XY(xyz_str.x, xyz_str.y);
    position_control.Set_Z(xyz_str.z);

    while (position_control.Check_XY(xyz_str.x, xyz_str.y) == 0)
    {
        ros::spinOnce();
        ros::Duration(0.5).sleep();
    }
     while (position_control.Check_Z(xyz_str.z) == 0)
    {
        ros::spinOnce();
        ros::Duration(0.5).sleep();
    }
    while(QR == true)
    {
        mylist.Send<string>("state", "land");
    }
    };

    QR_code.Get<std_msgs::Float32MultiArray>(barcodeCallback);
    // MYTOPIC barcode_pos_sub_topic("/template_center", 10);

    // auto barcodePositionCallback = [&](const std_msgs::Float32MultiArray::ConstPtr& msg)
    // {
    //     ROS_INFO("get......");
    //     A=true;
    //     // if (msg->data.size() < 3)
    //     // {
    //     //     ROS_ERROR("Invalid barcode position data received.");
    //     //     return;
    //     // }
    //     if(AA == true)
    //     {
    //         AA = false;
    //         double center_x = msg->data[0];
    //         double center_y = msg->data[1];
    //         double center_z = msg->data[2];
    //         xyz_str.x = center_x;
    //         xyz_str.y = center_y;
    //         xyz_str.z = center_z;

    //         position_control.Set_XY(xyz_str.x, xyz_str.y);
    //         position_control.Set_Z(xyz_str.z);
    //         while (position_control.Check_XY(xyz_str.x, xyz_str.y) == 0)
    //         {
    //             ros::spinOnce();
    //             ros::Duration(0.5).sleep();
    //         }
    //     }
    // };
    // barcode_pos_sub_topic.Get<std_msgs::Float32MultiArray>(barcodePositionCallback);

    while (ros::ok())
    {
        ros::spinOnce();
        if(A==true)
        {
            cout << "Current Step: " << step << ", Small Step: " << small_step << endl;
            switch (step)
        {
            /******************************************识别21，20，19，18 */
            case 1:
                for (small_step = 1; small_step <= 4; small_step++)
                {
                    cout << "Step1, small_step1: " << small_step << endl;
                     for (i = 1; i <= 3; i++)
                    {
                        myros.Delay(1000);
                        cout << "正在识别..." << endl;
                        if (recognition_success)
                        {
                            j_light.data = true;
                            jiguangbi.Send(j_light);
                            break;
                        }
                        else
                        {
                            ROS_INFO("false...");
                        }
                    }
                    position_control.Set_XY(xyz_str.x, xyz_str.y);
                    while (position_control.Check_XY(xyz_str.x, xyz_str.y) == 0)
                    {
                        ros::spinOnce();
                        ros::Duration(0.5).sleep();
                    }
                    ros::Duration(1).sleep();
                    xyz_str.x += 0.5;
                }
                xyz_str.x -= 0.5;
                if (small_step > 4)
                    {
                        small_step = 1;
                        step++;
                        cout << "当前位置: x = " << xyz_str.x << ", y = " << xyz_str.y << endl;
                    }
            break;

            /******************************************识别14，10，8，4和3，7，9，13，17//16，12，6，2和1，5，11，15 */
            case 2:
                static int step2_execution_count = 0;
                static int step3_execution_count = 0;
                for (small_step2 = 1; small_step2 <= 2; small_step2++)
                {
                    if (step2_execution_count >= 4)
                    {
                        step++;
                        break;
                    }
                    switch (step1)
                    {
                        case 1:
                            for (small_step1 = 1; small_step1 <= 4; small_step1++)
                            {
                                cout << "step2 , small_step1: " << small_step1 << endl;
                                position_control.Set_XY(xyz_str.x, xyz_str.y);
                                while (position_control.Check_XY(xyz_str.x, xyz_str.y) == 0)
                                {
                                    ros::spinOnce();
                                    ros::Duration(0.5).sleep();
                                }
                                ros::Duration(1).sleep();
                                xyz_str.y -= 0.5;
                                for (i = 1; i <= 3; i++)
                                {
                                    myros.Delay(1000);
                                    cout << "正在识别..." << endl;
                                    if (recognition_success)
                                    {
                                        j_light.data = true;
                                        jiguangbi.Send(j_light);
                                        break;
                                    }
                                    else
                                    {
                                        ROS_INFO("false...");
                                    }
                                }
                            }
                            xyz_str.x += 0.01;
                            xyz_str.y += 0.01;
                            // xyz_str.y += 0.5;
                            position_control.Set_XY(xyz_str.x, xyz_str.y);
                            while (position_control.Check_XY(xyz_str.x, xyz_str.y) == 0)
                            {
                                ros::spinOnce();
                                ros::Duration(0.5).sleep();
                            }
                            ros::Duration(1).sleep();
                            for (i = 1; i <= 3; i++)
                            {
                                myros.Delay(1000);
                                cout << "正在识别..." << endl;
                                if (recognition_success)
                                {
                                    j_light.data = true;
                                    jiguangbi.Send(j_light);
                                    break;
                                }
                                else
                                {
                                    ROS_INFO("false...");
                                }
                            }
                            xyz_str.x += 0.5;
                            xyz_str.y += 0.01;
                            // xyz_str.y += 0.5;
                            position_control.Set_XY(xyz_str.x, xyz_str.y);
                            while (position_control.Check_XY(xyz_str.x, xyz_str.y) == 0)
                            {
                                ros::spinOnce();
                                ros::Duration(0.5).sleep();
                            }
                            ros::Duration(1).sleep();
                            cout << "当前位置: x = " << xyz_str.x << ", y = " << xyz_str.y << endl;
                            if (small_step1 > 4)
                                {
                                    small_step1 = 1;
                                    step1++;
                                    step2_execution_count++;
                                    cout << "当前位置: x = " << xyz_str.x << ", y = " << xyz_str.y << endl;
                                }
                        break;

                        case 2:
                            for (small_step1 = 1; small_step1 <= 4; small_step1++)
                            {
                                cout << "step3 , small_step1: " << small_step1 << endl;
                                position_control.Set_XY(xyz_str.x, xyz_str.y);
                                while (position_control.Check_XY(xyz_str.x, xyz_str.y) == 0)
                                {
                                    ros::spinOnce();
                                    ros::Duration(0.5).sleep();
                                }
                                ros::Duration(1).sleep();
                                xyz_str.y += 0.5;
                                for (i = 1; i <= 3; i++)
                                {
                                    myros.Delay(1000);
                                    cout << "正在识别..." << endl;
                                    if (recognition_success)
                                    {
                                        j_light.data = true;
                                        jiguangbi.Send(j_light);
                                        break;
                                    }
                                    else
                                    {
                                        ROS_INFO("false...");
                                    }
                                }
                            }
                            // xyz_str.y -= 0.5;
                            xyz_str.y += 0.01;
                            if(step3_execution_count== 0)
                            {xyz_str.x += 0.01;
                            position_control.Set_XY(xyz_str.x, xyz_str.y);
                            while (position_control.Check_XY(xyz_str.x, xyz_str.y) == 0)
                            {
                                ros::spinOnce();
                                ros::Duration(0.5).sleep();
                            }
                            ros::Duration(1).sleep();
                            for (i = 1; i <= 3; i++)
                            {
                                myros.Delay(1000);
                                cout << "正在识别..." << endl;
                                if (recognition_success)
                                {
                                    j_light.data = true;
                                    jiguangbi.Send(j_light);
                                    break;
                                }
                                else
                                {
                                    ROS_INFO("false...");
                                }
                            }}
                            xyz_str.y += 0.01;
                            if(step3_execution_count== 0)
                            {xyz_str.x += 0.5;
                            position_control.Set_XY(xyz_str.x, xyz_str.y);
                            while (position_control.Check_XY(xyz_str.x, xyz_str.y) == 0)
                            {
                                ros::spinOnce();
                                ros::Duration(0.5).sleep();
                            }
                            ros::Duration(1).sleep();
                            for (i = 1; i <= 3; i++)
                            {
                                myros.Delay(1000);
                                cout << "正在识别..." << endl;
                                if (recognition_success)
                                {
                                    j_light.data = true;
                                    jiguangbi.Send(j_light);
                                    break;
                                }
                                else
                                {
                                    ROS_INFO("false...");
                                }
                            }}
                            if(step3_execution_count== 1)
                            {
                            xyz_str.y += 0.01;
                            xyz_str.x += 0.01;
                            position_control.Set_XY(xyz_str.x, xyz_str.y);
                            while (position_control.Check_XY(xyz_str.x, xyz_str.y) == 0)
                            {
                                ros::spinOnce();
                                ros::Duration(0.5).sleep();
                            }
                            for (i = 1; i <= 3; i++)
                            {
                                myros.Delay(1000);
                                cout << "正在识别..." << endl;
                                if (recognition_success)
                                {
                                    j_light.data = true;
                                    jiguangbi.Send(j_light);
                                    break;
                                }
                                else
                                {
                                    ROS_INFO("false...");
                                }
                            }}
                            cout << "当前位置: x = " << xyz_str.x << ", y = " << xyz_str.y << endl;
                            if (small_step1 > 4)
                                {
                                    small_step1 = 1;
                                    step1= 1;
                                    step2_execution_count++;
                                    step3_execution_count++;
                                    cout << "当前位置: x = " << xyz_str.x << ", y = " << xyz_str.y << endl;
                                }
                        break;
                    }
                }
            break;

            case 3:
                xyz_str.y+= 0.5;
                position_control.Set_XY(xyz_str.x, xyz_str.y);
                while (position_control.Check_XY(xyz_str.x, xyz_str.y) == 0)
                    {
                        ros::spinOnce();
                        ros::Duration(0.5).sleep();
                    }
                ros::Duration(1).sleep();
                // for (i = 1; i <= 3; i++)
                //     {
                //         myros.Delay(1000);
                //         cout << "正在识别..." << endl;
                //         if (recognition_success)
                //         {
                //             j_light.data = true;
                //             jiguangbi.Send(j_light);
                //             break;
                //         }
                //         else
                //         {
                //             ROS_INFO("false...");
                //         }
                //     }
                for(small_step= 1; small_step<= 7; small_step++)
                {
                    cout << "step4, small_step1: " << small_step << endl;
                    position_control.Set_XY(xyz_str.x, xyz_str.y);
                    while (position_control.Check_XY(xyz_str.x, xyz_str.y) == 0)
                        {
                            ros::spinOnce();
                            ros::Duration(0.5).sleep();
                        }
                    ros::Duration(1).sleep();
                    xyz_str.x-=0.5;
                    for (i = 1; i <= 3; i++)
                    {
                        myros.Delay(1000);
                        cout << "正在识别..." << endl;
                        if (recognition_success)
                        {
                            j_light.data = true;
                            jiguangbi.Send(j_light);
                            break;
                        }
                        else
                        {
                            ROS_INFO("false...");
                        }
                    }
                }
                if(small_step > 7)
                    {
                        small_step = 1;
                        step++;
                        xyz_str.x += 0.5;
                        cout << "当前位置: x = " << xyz_str.x << ", y = " << xyz_str.y << endl;
                    }
            break;
            /***************返回路径**************降落路径 */
        }
        }

         if (step >= 4)
             {
        A=false;
        if(XXX == true)
        {
            XXX = false;
                // xyz_str.x+=0.3;
                // xyz_str.y-=2.0;
                xyz_str.x = gan_init.x1;
                xyz_str.y = gan_init.y1;
                position_control.Set_XY(xyz_str.x, xyz_str.y);
                while(position_control.Check_XY(xyz_str.x, xyz_str.y) == 0)
                {
                    ros::spinOnce();
                    ros::Duration(0.5).sleep();
                }
                xyz_str.z-=0.23;

                position_control.Set_Z(xyz_str.z);
                while(position_control.Check_Z(xyz_str.z) == 0)
                {
                    ros::spinOnce();
                    ros::Duration(0.5).sleep();
                }
                // while(QR == true)
                // {
                    // mylist.Send<string>("state", "land");
                // }
            }
            }
        rate.sleep();
    }
    return 0;
}


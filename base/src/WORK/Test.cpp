#include "ros/ros.h"
#include <string>
#include <vector>
#include <cmath>
#include <iostream>
#include <functional>
#include <utility> // std::pair
#include "std_msgs/Float32MultiArray.h" // data
#include <boost/function.hpp>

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
#include <mavros_msgs/AttitudeTarget.h>// Posture
#include <tf/transform_datatypes.h>//tf

/******************/

#include "base/SYS/Some_define.hpp"
#include "base/APP/Position_Control.hpp"

using namespace std;

struct XY
{
    f64 x;
    f64 y;
    f64 z;
};
XY xyz_str;

/**************************变量声明 */

geometry_msgs::PoseStamped current_position;
mavros_msgs::State current_state;
ros::Rate* global_rate;

void stateCallback(const mavros_msgs::State::ConstPtr& msg)
{
    current_state = *msg;
}

void positionCallback(const geometry_msgs::PoseStamped::ConstPtr& msg) 
{
    current_position = *msg;
}

int main(int argc, char ** argv)
{
    xyz_str.x = 0.0;
    xyz_str.y = 0.0;
    xyz_str.z = 1.5;
    MYROS myros(argc, argv, "test1");
    MYTOPIC local_pos_pub_topic("mavros/setpoint_position/local", 10);
    MYTOPIC position_sub_topic("mavros/local_position/pose", 10);
    MYTOPIC state_sub_topic("mavros/state", 10);
    state_sub_topic.Get<mavros_msgs::State>(stateCallback);
    position_sub_topic.Get<geometry_msgs::PoseStamped>(positionCallback);

    POSITION_CONTROL position_control;
    MYLIST mylist;
    mylist.Send<i32>("takeoff", 1);

    /***********************************************起飞 */
    ros::Rate rate(20.0);
    global_rate = &rate;

    while (ros::ok())
    {
        ros::spinOnce();
        while (position_control.Check_Z(xyz_str.z) == 0)
        {
            ros::spinOnce();
            ros::Duration(0.5).sleep();
        }
        myros.Delay(5000000);
        // xyz_str.x+=0.5;
        // while (position_control.Check_XY(xyz_str.x, xyz_str.y) == 0)
        // {
        //     ros::spinOnce();
        //     ros::Duration(0.5).sleep();
        // }
        // ros::Duration(1).sleep();
        // xyz_str.y+=0.5;
        // while (position_control.Check_XY(xyz_str.x, xyz_str.y) == 0)
        // {
        //     ros::spinOnce();
        //     ros::Duration(0.5).sleep();
        // }
        //  mylist.Send<string>("state", "land");
        rate.sleep();
        break;
    }
    return 0;
}

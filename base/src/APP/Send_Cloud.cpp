#include <ros/ros.h>
#include "base/cloud_date.h"
#include <sensor_msgs/LaserScan.h>
#include "base/SYS/MyROS.hpp"
#include "base/PTC/MyTopic.hpp"
#include "base/PTC/MyList.hpp"
#include "base/HW/MyCloud.hpp"
#include <memory>


struct CLOUD_STATE
{
    f32 x_min;
    f32 x_max;
    f32 y_min;
    f32 y_max;

    f32 cloud_size;
    f32 cloud_min;
    f32 cloud_max;

    f32 ignore_range;
    u8 is_resize;
}cloud_state;


ros::Publisher cloud_pub;

int main(int argc, char** argv) 
{
    MYROS myros(argc, argv, "send_cloud");
    MYLIST mylist;

    // change filter
    unique_ptr<STRATEGY::METHOD> filter_method = make_unique<STRATEGY::SIMPLEFILTER>();
   // MYCLOUD<sensor_msgs::PointCloud> mycloud("/slam_cloud", "cloud_start","cloud_close", move(filter_method));  
    MYCLOUD<sensor_msgs::LaserScan> mycloud("/laser/scan", "cloud_start","cloud_close", move(filter_method));  //仿真

    cloud_state.x_min = mylist.Get<f32>("yaml_x_min", 0);
    cloud_state.x_max = mylist.Get<f32>("yaml_x_max", 0);
    cloud_state.y_min = mylist.Get<f32>("yaml_y_min", 0);
    cloud_state.y_max = mylist.Get<f32>("yaml_y_max", 0);
    cloud_state.cloud_size = mylist.Get<f32>("yaml_cloud_size", 0);
    cloud_state.ignore_range = mylist.Get<f32>("yaml_ignore_range", 0);
    cloud_state.is_resize = mylist.Get<i32>("yaml_is_resize", 0);

    mycloud.Cloud_Config(cloud_state.x_min, cloud_state.x_max, 
                                                cloud_state.y_min, cloud_state.y_max,
                                                cloud_state.cloud_size,
                                                cloud_state.ignore_range,
                                                cloud_state.is_resize
                                                );

    ros::NodeHandle nh;
    cloud_pub = nh.advertise<base::cloud_date>("cloud_start", 1);                                            
    base::cloud_date cloud_msg;

    while (ros::ok()) 
    {
        cloud_pub.publish(cloud_msg);
        myros.Delay(30);
        ros::spinOnce();
    }
}


#include <ros/ros.h>
#include <geometry_msgs/PoseStamped.h>
#include <mavros_msgs/State.h>
#include <mavros_msgs/CommandBool.h>
#include <mavros_msgs/SetMode.h>
#include <std_msgs/Bool.h>
#include <std_msgs/Float32MultiArray.h>
#include <math.h>
#include <base/cloud_date.h>
#include <base/gan.h>

// ========== 全局变量 ==========
mavros_msgs::State current_state;
void state_cb(const mavros_msgs::State::ConstPtr& msg) 
{
    current_state = *msg;
}

geometry_msgs::PoseStamped current_pose;
void pose_cb(const geometry_msgs::PoseStamped::ConstPtr& msg) 
{
    current_pose = *msg;
}

// 杆位置相关
float pole_x = 0.0;
float pole_y = 0.0;
bool get_pole = 0;  //0-没有杆位置 1-获取到杆位置

// Service：手动给杆位置
bool set_pole_position_callback(base::gan::Request &req,base::gan::Response &res)
{
    pole_x = req.x1;
    pole_y = req.y1;
    get_pole = 1; 
    res.success = true;
    
    return true;
}

// 绿色识别
bool green_result = 0;// 结果是否为绿色 
bool green_check = 0; // 是否检测了
void green_cb(const std_msgs::Bool::ConstPtr& msg)
{
    green_result = msg->data;
    green_check = true;
}

// 二维码识别
float qr_code_number = 0.0;
bool get_qr_code = false;
void qr_code_cb(const std_msgs::Float32MultiArray::ConstPtr& msg)
{
    if (!get_qr_code && msg->data.size() >= 1) // 只获取一次get_qr_code，且至少有一个数据
    {
        qr_code_number = msg->data[0];  
        get_qr_code = true;
        ROS_INFO("识别到数字: %.0f", qr_code_number);
    }
}

// 距离计算
float distance(float x, float y, float z) 
{
    float dx = current_pose.pose.position.x - x;
    float dy = current_pose.pose.position.y - y;
    float dz = current_pose.pose.position.z - z;
    return sqrt(dx*dx + dy*dy + dz*dz);
}

typedef struct 
{
    float dx;
    float dy;
} MoveStep;  //航点的结构体

//激光笔控制相关
bool  has_turned = 0; // 判断当前点是否已经打开过激光笔
// 激光笔函数
void jiguangbi_turn(ros::Publisher& jiguangbi_pub,ros::Publisher& local_pos_pub,
    geometry_msgs::PoseStamped& pose,ros::Rate& rate)
{ 
    std_msgs::Bool jiguangbi_msg; //定义变量来发数据
    
    jiguangbi_msg.data = 1;// 打开激光笔
    jiguangbi_pub.publish(jiguangbi_msg); 

    // 停0.5s 保持发送位置
    ros::Time start_time = ros::Time::now();
    while (ros::ok() && (ros::Time::now() - start_time).toSec() < 0.5)
    {
        pose.header.stamp = ros::Time::now(); // 更新时间戳
        local_pos_pub.publish(pose);          // 发送当前位置
        
        ros::spinOnce();
        rate.sleep();
    }
    // 关闭激光笔,会自动关，可以不要
    jiguangbi_msg.data = 0;
    jiguangbi_pub.publish(jiguangbi_msg);

}
// ========== 主函数 ==========
int main(int argc, char **argv)
{   
    setlocale(LC_ALL,"");
    ros::init(argc, argv, "renwu2_node");
    ros::NodeHandle nh;
    ros::Time last_time = ros::Time::now(); //记录时间

    // ========== 订阅 发布 服务 ===========
    ros::Subscriber state_sub = nh.subscribe<mavros_msgs::State>
            ("/mavros/state", 10, state_cb);
    ros::Publisher local_pos_pub = nh.advertise<geometry_msgs::PoseStamped>
            ("set_position", 10);
    ros::Subscriber pose_sub = nh.subscribe<geometry_msgs::PoseStamped>
            ("/mavros/local_position/pose", 10, pose_cb);
    ros::ServiceClient arming_client = 
            nh.serviceClient<mavros_msgs::CommandBool>("/mavros/cmd/arming");
    ros::ServiceClient set_mode_client = 
            nh.serviceClient<mavros_msgs::SetMode>("/mavros/set_mode");
    
    // 杆服务
    ros::ServiceServer pole_service = nh.advertiseService(
            "/set_pole", set_pole_position_callback);
    
    // 绿色识别
    ros::Subscriber green_sub = nh.subscribe<std_msgs::Bool> 
             ("/recognition_result", 10, green_cb);
    
    // 激光笔控制
    ros::Publisher jiguangbi_pub = nh.advertise<std_msgs::Bool>
            ("/jiguangbi", 10);
    
    // 二维码识别
    ros::Subscriber qr_sub = nh.subscribe<std_msgs::Float32MultiArray>
            ("/barcode_data", 10, qr_code_cb);
    
    // LED控制
    ros::Publisher led_pub = nh.advertise<std_msgs::Float32MultiArray>
            ("/led_control", 10);
    //飞完航点再打开前置   
    ros::Publisher shexiangtou_pub = nh.advertise<std_msgs::Bool>("/start_barcode", 10);

    ros::Rate rate(20.0);

    // 1. 等待飞控连接

    ROS_INFO(" 等待连接无人机");
    while (ros::ok() && !current_state.connected) 
    {
        ros::spinOnce();
        rate.sleep();
    }
    ROS_INFO("飞控连接成功!");

    ROS_INFO("等待确定当前位置");
    while (ros::ok() && current_pose.header.stamp.isZero())
    {
        ros::spinOnce();
        rate.sleep();
    }

    // 2. 起飞到1.5m
    float x = current_pose.pose.position.x;
    float y = current_pose.pose.position.y; 
    float z = 1.5f;  

    geometry_msgs::PoseStamped pose;

    // 3. OFFBOARD前先发送setpoint
    for (int i = 0; ros::ok() && i < 40; i++)
    {  
        pose.header.stamp = ros::Time::now();
        pose.pose.position.x = x;
        pose.pose.position.y = y;
        pose.pose.position.z = z;
        local_pos_pub.publish(pose);
        ros::spinOnce();
        rate.sleep();
    }

    // 4. OFFBOARD + 解锁
    mavros_msgs::SetMode offb_mode;
    offb_mode.request.custom_mode = "OFFBOARD";
    mavros_msgs::CommandBool arm_cmd;
    arm_cmd.request.value = true;
    ros::Time last_request = ros::Time::now();

    ROS_INFO("正在切OFFBOARD模式并解锁...");

    while (ros::ok()) 
    {
        if (current_state.mode != "OFFBOARD" && 
            (ros::Time::now() - last_request > ros::Duration(2.0))) 
        {
            if (set_mode_client.call(offb_mode) && offb_mode.response.mode_sent) 
            {
                ROS_INFO(" OFFBOARD模式已激活");
            }
            last_request = ros::Time::now();
        } 
        else if (!current_state.armed &&
                 (ros::Time::now() - last_request > ros::Duration(2.0)))
        {
            if (arming_client.call(arm_cmd) && arm_cmd.response.success) 
            {
                ROS_INFO("无人机已解锁");
            }
            last_request = ros::Time::now();
        }

        pose.header.stamp = ros::Time::now();
        pose.pose.position.x = x;
        pose.pose.position.y = y;
        pose.pose.position.z = z;
        local_pos_pub.publish(pose);

        if (current_state.mode == "OFFBOARD" && current_state.armed)
        {
            break;
        }
        ros::spinOnce();
        rate.sleep();
    }

    ROS_INFO("正在飞到1.5m");
    while (ros::ok() && distance(x,y,z) > 0.3f)   
    {  
        pose.header.stamp = ros::Time::now();
        pose.pose.position.x = x;
        pose.pose.position.y = y;
        pose.pose.position.z = z;
        local_pos_pub.publish(pose);
        ros::spinOnce();
        rate.sleep();
    }

    // 5. 飞到初始点
    x = x + 0.5f;
    y = y + 2.0f;
    ROS_INFO("正在飞往起点 A: (%.2f, %.2f, %.2f)", x, y, z);

    while (ros::ok() && distance(x,y,z) > 0.3f)
    {  
        pose.header.stamp = ros::Time::now();
        pose.pose.position.x = x;
        pose.pose.position.y = y;
        pose.pose.position.z = z;
        local_pos_pub.publish(pose);
        ros::spinOnce();
        rate.sleep();
    }
     
    last_time = ros::Time::now(); //用 last_time 计算时间差
    has_turned = 0; //标记为没开
    //第一个点也要开激光笔
    while (ros::ok() && (ros::Time::now() - last_time).toSec() < 3.0) //稳定2s
    {
         ROS_INFO(" 稳定中");
         pose.header.stamp = ros::Time::now();
         local_pos_pub.publish(pose);
        
        if (!has_turned)
        {
            ros::spinOnce(); 
            if (green_check && green_result)
            {
                jiguangbi_turn(jiguangbi_pub, local_pos_pub, pose, rate);
                has_turned= 1; 
            }
        }
        rate.sleep();
    }

    // 6. 航点
    MoveStep path[] = 
    {
        { 0.0f,  0.5f},   //左移0.5
        { 0.5f,  0.0f},    //前移0.5
        { 0.0f, -0.5f},  { 0.5f,  0.0f},  
        { 0.0f,  0.5f},  { 0.5f,  0.0f},  
        { 0.5f,  0.0f},  { 0.5f,  0.0f},  { 0.5f,  0.0f},  
        { 0.0f, -0.5f},  {-0.5f,  0.0f},  {-0.5f,  0.0f},  
        {-0.5f,  0.0f},  { 0.0f, -0.5f},  { 0.5f,  0.0f},  
        { 0.5f,  0.0f},  { 0.5f,  0.0f},  { 0.0f, -0.5f},  
        {-0.5f,  0.0f},  {-0.5f,  0.0f},  {-0.5f,  0.0f},  
        { 0.0f, -0.5f},  { 0.5f,  0.0f},  { 0.5f,  0.0f},  
        { 0.5f,  0.0f},  { 0.0f, -0.5f},  {-0.5f,  0.0f},  
        {-0.5f,  0.0f},  {-0.5f,  0.0f}
    };
    int path_len = sizeof(path) / sizeof(path[0]);  //点的个数


    // 7. 飞航点 + 检测绿色 + 激光笔打点
    float timeout = 10.0f;   //10s超时
    last_time = ros::Time::now();

    for (int i = 0; i < path_len && ros::ok(); i++) 
    {
        x += path[i].dx;
        y += path[i].dy;

        last_time = ros::Time::now(); //更新时间
        bool reached = false;  
        has_turned = 0;// 判断当前点是否已经打开过激光笔
       
        while (ros::ok() && !reached)
        {
            if ((ros::Time::now() - last_time).toSec() > timeout)  
            {
                ROS_WARN("点 %d 超时,跳过", i+2);
                break;
            }

            pose.header.stamp = ros::Time::now(); //更新时间戳，否则飞控可能判定为过期数据
            pose.pose.position.x = x;
            pose.pose.position.y = y;
            pose.pose.position.z = z;
            local_pos_pub.publish(pose);

            ros::spinOnce();
            rate.sleep();

            if (distance(x,y,z) < 0.3f) 
            {
                reached = true; //到达,置1
                ROS_INFO("点%d 到达: (%.2f, %.2f, %.2f)", i+2, x, y, z);
                // ros::Duration(1.5).sleep(); 停1.5s换成下面的

                // 到达后检测绿色
                green_check = 0;   //每次都重新检测，所以清零
                has_turned = 0;

                last_time = ros::Time::now(); //记录当前时间，来等2s
                  
                while ((ros::Time::now() - last_time).toSec() < 2)//每个点都停2s
                {
                    pose.header.stamp = ros::Time::now();
                    local_pos_pub.publish(pose); // 维持位置
                                
                    // 如果没打开过激光，就检测
                    if (!has_turned)
                    {
                        ros::spinOnce(); // 更新回调
                    
                        // 收到数据(green_check)而且为绿色(green_result)
                        if (green_check && green_result)
                        {
                            ROS_INFO("检测到绿色，打开激光笔");
                            
                            has_turned = 1; //已经打开
                            jiguangbi_turn(jiguangbi_pub, local_pos_pub, pose, rate);
                        }
                    }
                    rate.sleep();
                }          
            }
        }
    }

    // 8. 等待杆位置
    if (!get_pole)
    {
        // ROS_INFO(" rosservice call /set_pole "x1: 0.0 y1: 0.0"");  //两个引号会报错，Tab双击自动补齐
        ROS_WARN("rosservice call /set_pole \"x1: 0.0 y1: 0.0\""); // \" = "
        
        last_time = ros::Time::now();
        float wait_timeout = 6.0f;  //6s超时
        
        while (ros::ok() && !get_pole)
        {
            if ((ros::Time::now() - last_time).toSec() > wait_timeout)
            {
                ROS_WARN("等待杆超时");
                break;
            }
            
            // 保持悬停
            pose.header.stamp = ros::Time::now();
            pose.pose.position.x = x;
            pose.pose.position.y = y;
            pose.pose.position.z = z;
            local_pos_pub.publish(pose);
            
            ros::spinOnce();
            rate.sleep();
        }
    }

        // 准备识别条形码
        std_msgs::Bool start_msg;
        start_msg.data = true;
        shexiangtou_pub.publish(start_msg); //关闭下视摄像头，打开前置

    // 9. 飞往杆的位置
    if (get_pole)
    {
        ROS_INFO("杆位置: (%.2f, %.2f)", pole_x, pole_y);      
        // 接近（保持0.5米安全距离）
        float safe_distance = 0.5f;
              
        x = pole_x - safe_distance;  //杆位置-安全距离 = 要飞的位置
        y = pole_y ;
        z = 1.25f; //杆高


        while (ros::ok() && distance(x, y, z) > 0.3f) 
        {
            pose.header.stamp = ros::Time::now();
            pose.pose.position.x = x;
            pose.pose.position.y = y;
            pose.pose.position.z = z;
            local_pos_pub.publish(pose);
            ros::spinOnce();
            rate.sleep();
        }
        
        // 10. 识别二维码
        ROS_INFO("开始识别二维码");
        
            for (int i = 0; i < 3 && ros::ok(); i++) //重复识别3次
            { 
                last_time = ros::Time::now(); //每个for都更新一次时间
                while ((ros::Time::now() - last_time).toSec() < 2.0) //每次2s超时
                {
                    pose.header.stamp = ros::Time::now();
                    local_pos_pub.publish(pose); //保持发当前位置
                    ros::spinOnce();
                    
                    if (get_qr_code) 
                    {
                        ROS_INFO(" 识别成功");
                        break;
                    }
                    rate.sleep();
                }
                
                if (get_qr_code) break;  //识别到就跳出循环
                else ROS_INFO("第 %d次未识别到",i);
            }
        
        
        // // 11. LED闪烁
        // if (get_qr_code)
        // {
          
        //     ROS_INFO("LED闪烁 %.0f 次", qr_code_number);
         
        //     std_msgs::Float32MultiArray led_msg;
        //     led_msg.data.push_back(qr_code_number);
        //     led_pub.publish(led_msg);          

        // }
        // else
        // {
        //     ROS_WARN(" 未识别到二维码,使用默认值2");
        //     qr_code_number = 2.0;
        // }
    }

    // 12. 飞往降落点
    x = 0;
    y = qr_code_number * 0.1f;
    z = 1.25f;
    ROS_INFO(" 飞往降落点: (%.2f, %.2f)", x, y);
      
    while (ros::ok() && distance(x, y, z) > 0.3f)
    {
        pose.header.stamp = ros::Time::now();
        pose.pose.position.x = x;
        pose.pose.position.y = y;
        pose.pose.position.z = z;
        local_pos_pub.publish(pose);
        ros::spinOnce();
        rate.sleep();
    }
    
    // 13. 降落
    ros::param::set("/state", "land");  // 设置land，INoffboard.cpp检测
    ros::Time land_start = ros::Time::now();

    while ((ros::Time::now() - land_start).toSec() < 2.0)  //循环2s
    {
        // 继续发送位置，维持OFFBOARD直到切land
        pose.header.stamp = ros::Time::now();
        local_pos_pub.publish(pose);
        
        ros::spinOnce();  //继续处理回调callback

        if (current_state.mode == "AUTO.LAND")
        {
            ROS_INFO("LAND模式");
            break;
        }
        rate.sleep();    //控制频率20Hz,先把所有该做的工作全部完成,再在周期的最后，
                         //rate.sleep() 来延时剩余的时间，保证20Hz。
        
    }
      
        while (ros::ok()) 
        {
            // 判断：高度低于0.2m 且 上锁
            if (current_pose.pose.position.z < 0.2f && !current_state.armed) 
            {
                ROS_INFO("降落完成");
                break; //退出
            }
            
            // 如果超时
            if ((ros::Time::now() - land_start).toSec() > 20.0f) 
            {
                ROS_WARN("降落超时");
                ros::param::set("/state", "land"); //继续降落
            }
            
            ros::spinOnce();
            rate.sleep();
        }
    
    return 0;
}

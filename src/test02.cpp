#include <iostream>
#include <unistd.h>

#include <ros/ros.h>
#include <geometry_msgs/Point.h>
#include <geometry_msgs/Vector3.h>

#include <falcon/core/FalconDevice.h>
#include <falcon/firmware/FalconFirmwareNovintSDK.h>
#include <falcon/comm/FalconCommLibUSB.h>
#include <falcon/kinematic/FalconKinematicStamper.h>

using namespace libnifalcon;

int main(int argc, char** argv)
{
    ros::init(argc, argv, "falcon_velocity_publisher");
    ros::NodeHandle nh;
    
    // 发布位置和速度
    ros::Publisher pos_pub = nh.advertise<geometry_msgs::Point>("falcon_position", 10);
    ros::Publisher vel_pub = nh.advertise<geometry_msgs::Vector3>("falcon_velocity", 10);

    FalconDevice falcon;

    // 使用 libusb 通信
    falcon.setFalconComm<FalconCommLibUSB>();

    // 使用 Novint 固件
    falcon.setFalconFirmware<FalconFirmwareNovintSDK>();

    // 使用标准运动学模型
    falcon.setFalconKinematic<FalconKinematicStamper>();

    // 打开第 0 个设备
    if (!falcon.open(0))
    {
        std::cerr << "Failed to open Falcon device" << std::endl;
        return -1;
    }

    // 如果没有固件，自动加载
    if (!falcon.isFirmwareLoaded())
    {
        std::cout << "Loading firmware..." << std::endl;
        falcon.loadFirmware(10, false);
    }

    std::cout << "Firmware loaded, start reading position and calculating velocity..." << std::endl;

    ros::Rate rate(100); // 100 Hz
    double dt = 0.01;    // 时间间隔 = 1/100 秒

    // 初始化前一时刻位置
    std::array<double, 3> pos_prev = {0.0, 0.0, 0.0};
    bool first_read = true;

    while (ros::ok())
    {
        // 读一次 I/O
        falcon.runIOLoop();

        // 获取当前位置
        std::array<double, 3> pos = falcon.getPosition();

        // 发布位置
        geometry_msgs::Point pos_msg;
        pos_msg.x = pos[0];
        pos_msg.y = pos[1];
        pos_msg.z = pos[2];
        pos_pub.publish(pos_msg);

        // 计算速度（数值微分）
        geometry_msgs::Vector3 vel_msg;
        if (!first_read)
        {
            vel_msg.x = (pos[0] - pos_prev[0]) / dt;
            vel_msg.y = (pos[1] - pos_prev[1]) / dt;
            vel_msg.z = (pos[2] - pos_prev[2]) / dt;
            vel_pub.publish(vel_msg);

            std::cout << "Position: x=" << pos[0] << "  y=" << pos[1] << "  z=" << pos[2]
                      << " | Velocity: vx=" << vel_msg.x << "  vy=" << vel_msg.y << "  vz=" << vel_msg.z
                      << " m/s" << std::endl;
        }
        else
        {
            // 第一次读取，速度为0
            vel_msg.x = 0.0;
            vel_msg.y = 0.0;
            vel_msg.z = 0.0;
            vel_pub.publish(vel_msg);
            first_read = false;
            
            std::cout << "First reading, velocity set to zero." << std::endl;
        }

        // 保存当前位置为下一次的前一位置
        pos_prev = pos;

        ros::spinOnce();
        rate.sleep();
    }

    return 0;
}

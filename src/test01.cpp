#include <iostream>
#include <unistd.h>

#include <ros/ros.h>
#include <geometry_msgs/Point.h>

#include <falcon/core/FalconDevice.h>
#include <falcon/firmware/FalconFirmwareNovintSDK.h>
#include <falcon/comm/FalconCommLibUSB.h>
#include <falcon/kinematic/FalconKinematicStamper.h>

using namespace libnifalcon;

int main(int argc, char** argv)
{
    ros::init(argc, argv, "falcon_position_publisher");
    ros::NodeHandle nh;
    ros::Publisher pos_pub = nh.advertise<geometry_msgs::Point>("falcon_position", 10);

    FalconDevice falcon;

    // 使用 libusb 通信
    falcon.setFalconComm<FalconCommLibUSB>();

    // 使用 nVent 固件（推荐）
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

    std::cout << "Firmware loaded, start reading and publishing position..." << std::endl;

    ros::Rate rate(100); // 100 Hz

    while (ros::ok())
    {
        // 读一次 I/O
        falcon.runIOLoop();

        // 获取末端位置
        std::array<double, 3> pos = falcon.getPosition();

        // 创建并发布消息
        geometry_msgs::Point msg;
        msg.x = pos[0];
        msg.y = pos[1];
        msg.z = pos[2];
        pos_pub.publish(msg);

        std::cout << "Published Position: "
                  << "x=" << pos[0] << "  "
                  << "y=" << pos[1] << "  "
                  << "z=" << pos[2] << std::endl;

        ros::spinOnce();
        rate.sleep();
    }

    return 0;
}

#ifndef TF_SEEKER__DETECTION3DTOTF_HPP_
#define TF_SEEKER__DETECTION3DTOTF_HPP_

#include <memory>

#include "rclcpp/rclcpp.hpp"
#include "tf2_ros/transform_broadcaster.h"
#include "vision_msgs/msg/detection3_d_array.hpp"
#include "geometry_msgs/msg/transform_stamped.hpp"

namespace tf_seeker
{

class Detection3DToTf : public rclcpp::Node
{
public:
  Detection3DToTf();

private:
  void detection_callback(const vision_msgs::msg::Detection3DArray::SharedPtr msg);

  rclcpp::Subscription<vision_msgs::msg::Detection3DArray>::SharedPtr detection_sub_;
  std::shared_ptr<tf2_ros::TransformBroadcaster> tf_broadcaster_;
  geometry_msgs::msg::TransformStamped transform_;
};

}  //  namespace tf_seeker

#endif  // TF_SEEKER__DETECTION3DTOTF_HPP_

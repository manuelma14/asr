#include "laser/ObstacleDetectorNode.hpp"

#include <algorithm>
#include <cmath>
#include <limits>

#include "tf2_geometry_msgs/tf2_geometry_msgs.hpp"
#include "tf2/exceptions.h"
#include "tf2/time.h"

namespace laser
{

using std::placeholders::_1;

ObstacleDetectorNode::ObstacleDetectorNode()
: Node("obstacle_detector_node"),
  tf_buffer_(this->get_clock()),
  tf_listener_(tf_buffer_)
{
  declare_parameter("min_distance", 0.5);
  get_parameter("min_distance", min_distance_);

  RCLCPP_INFO(get_logger(), "ObstacleDetectorNode set to %f m", min_distance_);

  laser_sub_ = create_subscription<sensor_msgs::msg::LaserScan>(
    "input_scan", rclcpp::SensorDataQoS().reliable(),
    std::bind(&ObstacleDetectorNode::laser_callback, this, _1));

  obstacle_pub_ = create_publisher<std_msgs::msg::Bool>("obstacle", 100);
  obstacle_point_pub_ = create_publisher<geometry_msgs::msg::PointStamped>("nearest_obstacle", 10);

  tf_broadcaster_ = std::make_shared<tf2_ros::TransformBroadcaster>(*this);
}

bool ObstacleDetectorNode::is_obstacle(const sensor_msgs::msg::LaserScan & scan, float dist_thrld)
{
  float distance_min = std::numeric_limits<float>::infinity();
  for (float r : scan.ranges) {
    if (!std::isfinite(r)) {
      continue;
    }
    if (r < scan.range_min || r > scan.range_max) {
      continue;
    }
    distance_min = std::min(distance_min, r);
  }
  return std::isfinite(distance_min) && distance_min < dist_thrld;
}

void ObstacleDetectorNode::publish_obstacle_point_and_tf(
  const sensor_msgs::msg::LaserScan & scan,
  float dist_thrld)
{
  // Encuentra el punto más cercano válido
  size_t min_idx = 0;
  float distance_min = std::numeric_limits<float>::infinity();
  bool found = false;

  for (size_t i = 0; i < scan.ranges.size(); ++i) {
    float r = scan.ranges[i];
    if (!std::isfinite(r)) {
      continue;
    }
    if (r < scan.range_min || r > scan.range_max) {
      continue;
    }
    if (r < distance_min) {
      distance_min = r;
      min_idx = i;
      found = true;
    }
  }

  if (!found || distance_min >= dist_thrld) {
    return;
  }

  // Posición en laser
  float angle = scan.angle_min + min_idx * scan.angle_increment;
  float x = distance_min * std::cos(angle);
  float y = distance_min * std::sin(angle);

  // Construye PointStamped en marco del laser
  geometry_msgs::msg::PointStamped obstacle_point;
  obstacle_point.header = scan.header;
  obstacle_point.point.x = x;
  obstacle_point.point.y = y;
  obstacle_point.point.z = 0.0;

  try {
    // Transformar al marco del robot (base_link)
    geometry_msgs::msg::PointStamped obstacle_point_base;
    auto tf = tf_buffer_.lookupTransform("base_link", scan.header.frame_id, scan.header.stamp,
        tf2::durationFromSec(0.1));
    tf2::doTransform(obstacle_point, obstacle_point_base, tf);

    // Publica el PointStamped
    obstacle_point_pub_->publish(obstacle_point_base);

    // Publica TF del obstáculo como hijo nearest_obstacle
    geometry_msgs::msg::TransformStamped t;
    t.header.stamp = scan.header.stamp;        // coherente con el LaserScan
    t.header.frame_id = "base_link";           // marco del robot
    t.child_frame_id = "nearest_obstacle";
    t.transform.translation.x = obstacle_point_base.point.x;
    t.transform.translation.y = obstacle_point_base.point.y;
    t.transform.translation.z = obstacle_point_base.point.z;

    tf_broadcaster_->sendTransform(t);

  } catch (const tf2::TransformException & ex) {
    RCLCPP_WARN(get_logger(), "TF transform to base_link failed: %s", ex.what());
  }
}

void ObstacleDetectorNode::laser_callback(const sensor_msgs::msg::LaserScan::ConstSharedPtr & scan)
{
  std_msgs::msg::Bool obstacle_msg;
  obstacle_msg.data = is_obstacle(*scan, min_distance_);
  obstacle_pub_->publish(obstacle_msg);

  if (obstacle_msg.data) {
    publish_obstacle_point_and_tf(*scan, min_distance_);
  }
}

}  // namespace laser

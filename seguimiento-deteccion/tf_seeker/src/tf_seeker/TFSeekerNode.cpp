// Copyright 2024 Intelligent Robotics Lab
//
// Licensed under the Apache License, Version 2.0 (the "License");
// you may not use this file except in compliance with the License.
// You may obtain a copy of the License at
//
//     http://www.apache.org/licenses/LICENSE-2.0
//
// Unless required by applicable law or agreed to in writing, software
// distributed under the License is distributed on an "AS IS" BASIS,
// WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
// See the License for the specific language governing permissions and
// limitations under the License.


#include "tf2/LinearMath/Transform.h"
#include "tf2/transform_datatypes.h"
#include "tf2_ros/transform_broadcaster.h"
#include "geometry_msgs/msg/transform_stamped.hpp"
#include "tf2_geometry_msgs/tf2_geometry_msgs.hpp"

#include "geometry_msgs/msg/twist.hpp"

#include "rclcpp/rclcpp.hpp"

#include "tf_seeker/TFSeekerNode.hpp"


namespace tf_seeker
{

using namespace std::chrono_literals;

TFSeekerNode::TFSeekerNode()
: Node("tf_seeker"),
  tf_buffer_(),
  tf_listener_(tf_buffer_),
  vlin_pid_(0.0, 1.0, 0.0, 0.7),
  vrot_pid_(0.0, 1.0, 0.3, 1.0)
{
  vel_publisher_ = create_publisher<geometry_msgs::msg::Twist>("/cmd_vel", 10);
  timer_ = create_wall_timer(
    50ms, std::bind(&TFSeekerNode::control_cycle, this));
}

void
TFSeekerNode::control_cycle()
{
  tf2::Stamped<tf2::Transform> bf2target;
  tf2::Stamped<tf2::Transform> bf2obs;
  std::string error;

  geometry_msgs::msg::Twist twist;
  twist.linear.x = 0.0;
  twist.angular.z = 0.5;

  if (tf_buffer_.canTransform("base_footprint", "nearest_obstacle", tf2::TimePointZero, &error)) {
    auto bf2obs_msg = tf_buffer_.lookupTransform(
      "base_footprint", "nearest_obstacle", tf2::TimePointZero);

    auto dt = (this->now() - rclcpp::Time(bf2obs_msg.header.stamp)).seconds();
    if (dt < 0.2) {
      tf2::fromMsg(bf2obs_msg, bf2obs);

      double x = bf2obs.getOrigin().x();
      double y = bf2obs.getOrigin().y();

      double dist = sqrt(x * x + y * y);
      double ang = atan2(y, x);

      const double OBSTACLE_DISTANCE = 1.0;

      double att_x = OBSTACLE_DISTANCE;
      double att_y = 0.0;

      double rep_x = 0.0;
      double rep_y = 0.0;

      if (dist < OBSTACLE_DISTANCE) {
        double opposite = ang + M_PI;
        double comp_dist = OBSTACLE_DISTANCE - dist;

        rep_x = std::cos(opposite) * comp_dist;
        rep_y = std::sin(opposite) * comp_dist;
      }

      double res_x = att_x + rep_x;
      double res_y = att_y + rep_y;

      // Dirección y módulo
      double vff_angle = atan2(res_y, res_x);
      double vff_mod = sqrt(res_x * res_x + res_y * res_y);

      geometry_msgs::msg::Twist vff_twist;
      vff_twist.linear.x = std::clamp(vff_mod, 0.0, 0.30);
      vff_twist.angular.z = std::clamp(vff_angle, -0.5, 0.5);

      vel_publisher_->publish(vff_twist);
      return;
    }
  }

  if (tf_buffer_.canTransform("base_footprint", "target", tf2::TimePointZero, &error)) {
    auto bf2target_msg = tf_buffer_.lookupTransform(
      "base_footprint", "target", tf2::TimePointZero);

    auto dt = (this->now() - rclcpp::Time(bf2target_msg.header.stamp)).seconds();
    if (dt > 0.2) {
      vel_publisher_->publish(twist);
      return;
    }

    tf2::fromMsg(bf2target_msg, bf2target);

    double x_target = bf2target.getOrigin().x();
    double y_target = bf2target.getOrigin().y();

    double angle_target = atan2(y_target, x_target);
    double dist_target = sqrt(x_target * x_target + y_target * y_target);

    double vel_rot_target = std::clamp(vrot_pid_.get_output(angle_target), -2.0, 2.0);
    double vel_lin_target = std::clamp(vlin_pid_.get_output(dist_target - 1.0), -1.0, 1.0);

    twist.linear.x = vel_lin_target;
    twist.angular.z = vel_rot_target;
  }
  vel_publisher_->publish(twist);
}

}  //  namespace tf_seeker

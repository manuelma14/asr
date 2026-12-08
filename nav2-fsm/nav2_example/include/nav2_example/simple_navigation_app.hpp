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

#ifndef NAV2_EXAMPLE__SIMPLE_NAVIGATION_APP_HPP_
#define NAV2_EXAMPLE__SIMPLE_NAVIGATION_APP_HPP_

#include "rclcpp/rclcpp.hpp"
#include "geometry_msgs/msg/pose_stamped.hpp"
#include "nav2_example/navigation_client.hpp"
#include "std_msgs/msg/string.hpp"

class SimpleNavigationApp : public rclcpp::Node
{
public:
  SimpleNavigationApp();

  // Método para obtener el cliente de navegación (necesario para el executor)
  std::shared_ptr<NavigationClient> get_navigation_client() {return nav_client_;}

private:
  void control_cycle();

  enum class State
  {
    START,
    SEND_GOAL,
    NAVIGATING,
    WAIT
  };

  // Variable para guardar el estado actual de la FSM
  State current_state_ = State::START;

  std::shared_ptr<NavigationClient> nav_client_;
  rclcpp::Publisher<std_msgs::msg::String>::SharedPtr state_publisher_;

  std::vector<geometry_msgs::msg::PoseStamped> target_poses_;

  rclcpp::TimerBase::SharedPtr timer_;

  size_t current_waypoint_index_ = 0; // [0,4]
  rclcpp::Time stop_time_; // para hacer un wait de 5 segundos entre punto y punto
  int retry_count_ = 0;
};

#endif  // NAV2_EXAMPLE__SIMPLE_NAVIGATION_APP_HPP_

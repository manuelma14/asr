// Copyright 2026 Intelligent Robotics Lab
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

#include "nav2_example/simple_navigation_app.hpp"

SimpleNavigationApp::SimpleNavigationApp()
: Node("simple_navigation_app")
{
  // 1. Composición: La aplicación TIENE UN NavigationClient (no hereda)
  //    Patrón: Usar capacidades como componentes en lugar de herencias múltiples
  nav_client_ = std::make_shared<NavigationClient>();

  state_publisher_ = this->create_publisher<std_msgs::msg::String>("/robot_status", 10);

  // 2. Usar create_pose_stamped() para construir el objetivo
  target_poses_.push_back(nav_client_->create_pose_stamped(4.10, -0.18, 0.0));
  target_poses_.push_back(nav_client_->create_pose_stamped(4.01, -3.13, 0.0));
  target_poses_.push_back(nav_client_->create_pose_stamped(4.07, 0.97, 0.0));
  target_poses_.push_back(nav_client_->create_pose_stamped(-0.94, 0.85, 0.0));
  target_poses_.push_back(nav_client_->create_pose_stamped(-6.30, 0.03, 0.0));

  current_waypoint_index_ = 0;
  current_state_ = State::START;

  RCLCPP_INFO(get_logger(), "Aplicación de navegación iniciada");

  // 3. Timer periódico: patron NO BLOQUEANTE
  //    Permite que el nodo siga procesando callbacks mientras consulta estado
  timer_ = create_wall_timer(
    std::chrono::milliseconds(500),
    std::bind(&SimpleNavigationApp::control_cycle, this));
}

void SimpleNavigationApp::control_cycle()
{
  auto status_msg = std_msgs::msg::String();
  switch (current_state_) {
    case State::START:
      if (nav_client_->wait_for_action_server(std::chrono::seconds(1))) {
        RCLCPP_INFO(get_logger(), "Servidor disponible, preparado para navegar.");

        status_msg.data = "Servidor listo. Iniciando patrulla.";
        state_publisher_->publish(status_msg);

        current_state_ = State::SEND_GOAL;
      } else {
        RCLCPP_INFO(get_logger(), "Esperando al servidor...");
      }
      break;

    case State::SEND_GOAL:
      RCLCPP_INFO(get_logger(), "Enviando objetivo %zu de %zu...", current_waypoint_index_ + 1,
      target_poses_.size());

      status_msg.data = "Navegando hacia el waypoint " +
        std::to_string(current_waypoint_index_ + 1);
      state_publisher_->publish(status_msg);

      nav_client_->send_goal(target_poses_[current_waypoint_index_]);
      current_state_ = State::NAVIGATING;
      break;

    case State::NAVIGATING:
      if (!nav_client_->is_goal_done()) {
        auto feedback = nav_client_->get_feedback();
        if (feedback) {
          RCLCPP_INFO(get_logger(), "Distancia restante: %.2f m", feedback->distance_remaining);
        }
        return;
      }
      if (nav_client_->was_goal_successful()) {
        RCLCPP_INFO(get_logger(), "Navegación %zu completada con éxito",
        current_waypoint_index_ + 1);

        RCLCPP_INFO(get_logger(), "Iniciando espera en el punto...");

        status_msg.data = "Objetivo " + std::to_string(current_waypoint_index_ + 1) +
          " alcanzado! Esperando...";
        state_publisher_->publish(status_msg);

        retry_count_ = 0;
        stop_time_ = this->now();

        current_state_ = State::WAIT;
      } else {
        retry_count_++;
        if(retry_count_ <= 3) {
          RCLCPP_WARN(get_logger(), "Navegación %zu fallida. Se procede a reintentar.",
          current_waypoint_index_ + 1);

          status_msg.data = "Fallo en waypoint " + std::to_string(current_waypoint_index_ + 1);
          state_publisher_->publish(status_msg);

          current_state_ = State::SEND_GOAL;
        } else {
          RCLCPP_ERROR(get_logger(), "Se han agotado los reintentos para el punto %zu.",
          current_waypoint_index_ + 1);

          status_msg.data = "Fallo fatal: Punto " + std::to_string(current_waypoint_index_ + 1) +
            " inalcanzable.";
          state_publisher_->publish(status_msg);

          retry_count_ = 0;
          current_waypoint_index_ = (current_waypoint_index_ + 1) % target_poses_.size();
          current_state_ = State::SEND_GOAL;
        }
      }
      break;

    case State::WAIT:
      if ((this->now() - stop_time_).seconds() >= 5.0) {
        RCLCPP_INFO(get_logger(), "Espera terminada. Yendo al siguiente punto.");

        current_waypoint_index_ = (current_waypoint_index_ + 1) % target_poses_.size();
        current_state_ = State::SEND_GOAL;
      }
      break;
  }
}

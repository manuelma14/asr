// Dependencias:
#include "practica2/BumperNode.hpp"
#include "geometry_msgs/msg/twist.hpp"
#include "kobuki_ros_interfaces/msg/bumper_event.hpp"
#include <memory>

/*
DATOS NECESARIOS:

~/asr_ws$ ros2 topic info /cmd_vel
 Type: geometry_msgs/msg/Twist

~/asr_ws$ ros2 interface show geometry_msgs/msg/Twist
 '...'
 Vector3  linear
        float64 x
        float64 y
        float64 z
 Vector3  angular
        float64 x
        float64 y
        float64 z

~/asr_ws$ ros2 topic info /events/bumper
 Type: kobuki_ros_interfaces/msg/BumperEvent

~/asr_ws$ ros2 interface show kobuki_ros_interfaces/msg/BumperEvent
 '...'
 # bumper
 uint8 LEFT   = 0
 uint8 CENTER = 1
 uint8 RIGHT  = 2

 # state
 uint8 RELEASED = 0
 uint8 PRESSED  = 1

 uint8 bumper
 uint8 state
*/

using namespace std::chrono_literals;

BumperNode::BumperNode()
: Node("bumper_node"), // tendrá como nombre "bumper_node"
  // inicialización de los atributos (empieza parado):
  bumper_left_pressed_(false),
  bumper_center_pressed_(false),
  bumper_right_pressed_(false)
{
    /*
    basado en el subscription de la clase Nodo base:
        publisher_ = this->create_subscription<type>(
        "/topicname",
        int, (tamaño de la cola)
        std::bind(&Node::node_callback, this, std::placeholders::_1)
        );
    */
    // Suscrito en bumper:
  bumper_sub_ = this->create_subscription<kobuki_ros_interfaces::msg::BumperEvent>(
        "/events/bumper",
        10,
        std::bind(&BumperNode::bumper_callback, this, std::placeholders::_1)
  );

    /*
    basado en el publisher de la clase Nodo base:
        publisher_ = this->create_publisher<type>(
        "/topicname",
        int (tamaño de la cola)
        );
    */
    // Publica en velocidad:
  cmd_pub_ = this->create_publisher<geometry_msgs::msg::Twist>(
        "/cmd_vel",
        10
  );

    /*
    basado en la clase base:
        timer_ = this->create_wall_timer(
        periodo(ms),
        std::bind(&Node::timer_callback, this)
        );
    */
    // Buscamos un timer con frecuencia 10Hz
  timer_ = this->create_wall_timer(
        // 10Hz = 1/0.1
        100ms, // chrono literals
        std::bind(&BumperNode::timer_callback, this)
  );

  declare_parameter<double>("v", 0.2);   // m/s
  declare_parameter<double>("w", 0.5);   // rad/s

  RCLCPP_INFO(get_logger(), "Teleoperación reactiva con bumper inicializada.");
}

void
BumperNode::bumper_callback(const kobuki_ros_interfaces::msg::BumperEvent::SharedPtr msg)
{
  bool pressed = (msg->state == 1);
  switch(msg->bumper) { // es un PUNTERO, si fuese referencia sería msg.bumper
    case 0:     // left
      bumper_left_pressed_ = pressed;
      RCLCPP_INFO(get_logger(), "Bumper izquierdo %s", pressed ? "pulsado." : "libre.");
      break;
    case 1:     // center
      bumper_center_pressed_ = pressed;
      RCLCPP_INFO(get_logger(), "Bumper central %s", pressed ? "pulsado." : "libre.");
      break;
    case 2:     // right
      bumper_right_pressed_ = pressed;
      RCLCPP_INFO(get_logger(), "Bumper derecho %s", pressed ? "pulsado." : "libre.");
      break;
  }

  RCLCPP_INFO(get_logger(),
                "BUMPER IZQUIERDO: %d, BUMPER CENTRAL: %d, BUMPER DERECHO: %d.",
                bumper_left_pressed_, bumper_center_pressed_, bumper_right_pressed_);
}

void
BumperNode::timer_callback()
{
  auto msg = geometry_msgs::msg::Twist();

  double v = get_parameter("v").as_double();
  double w = get_parameter("w").as_double();

  if (bumper_left_pressed_ && !bumper_right_pressed_) {
    msg.angular.z = +w;     // gira a la izquierda
    msg.linear.x = 0.0;
  } else if (bumper_right_pressed_ && !bumper_left_pressed_) {
    msg.angular.z = -w;     // gira a la derecha
    msg.linear.x = 0.0;
  } else if (bumper_center_pressed_) {
    msg.linear.x = +v;     // avanza
    msg.angular.z = 0.0;
  } else {
    msg.linear.x = 0.0;     // se detiene
    msg.angular.z = 0.0;
  }

  cmd_pub_->publish(msg);
}

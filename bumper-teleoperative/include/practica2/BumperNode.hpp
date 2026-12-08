#ifndef PRACTICA2_BUMPER_NODE_HPP
#define PRACTICA2_BUMPER_NODE_HPP


#include "rclcpp/rclcpp.hpp" // dependencia a rclcpp
#include "geometry_msgs/msg/twist.hpp" // dependencia a /cmd_vel
#include "kobuki_ros_interfaces/msg/bumper_event.hpp" // dependencia a /events/bumper

class BumperNode : public rclcpp::Node // hereda de rclcpp: la clase base Nodo
{
public:
    // constructor: ---------------------------------------------------------------------
  BumperNode();

private:
    // funciones: -----------------------------------------------------------------------
  void bumper_callback(const kobuki_ros_interfaces::msg::BumperEvent::SharedPtr msg);   // subscriptor
  void timer_callback();

    //atributos: ------------------------------------------------------------------------

    // nodo suscrito al /events/bumper
  rclcpp::Subscription<kobuki_ros_interfaces::msg::BumperEvent>::SharedPtr bumper_sub_;

    // nodo publica en /cmd_vel
  rclcpp::Publisher<geometry_msgs::msg::Twist>::SharedPtr cmd_pub_;

    // variables para guardar el estado del bumper:
  bool bumper_left_pressed_;
  bool bumper_center_pressed_;
  bool bumper_right_pressed_;

    // siempre es así (un timer propio del nodo para controlar la frecuencia):
  rclcpp::TimerBase::SharedPtr timer_;
};

#endif  // PRACTICA2_BUMPER_NODE_HPP

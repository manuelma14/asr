#ifndef BT_EXAMPLES__BT_NODES__IS_PERSON_DETECTED_CONDITION_HPP_
#define BT_EXAMPLES__BT_NODES__IS_PERSON_DETECTED_CONDITION_HPP_

#include <behaviortree_cpp/condition_node.h>
#include <rclcpp/rclcpp.hpp>
#include <std_msgs/msg/bool.hpp>

class IsPersonDetectedCondition : public BT::ConditionNode {
public:
  IsPersonDetectedCondition(const std::string & name, const BT::NodeConfiguration & config);

  static BT::PortsList providedPorts();
  BT::NodeStatus tick() override;

private:
  rclcpp::Node::SharedPtr node_;
  rclcpp::Subscription<std_msgs::msg::Bool>::SharedPtr sub_;
  bool person_detected_ = false;
};

#endif  // BT_EXAMPLES__BT_NODES__IS_PERSON_DETECTED_CONDITION_HPP_

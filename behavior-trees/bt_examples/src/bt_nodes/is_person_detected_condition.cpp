#include "bt_examples/bt_nodes/is_person_detected_condition.hpp"

IsPersonDetectedCondition::IsPersonDetectedCondition(
  const std::string & name,
  const BT::NodeConfiguration & config)
: BT::ConditionNode(name, config)
{
  if (!config.blackboard->get("node", node_)) {
    throw BT::RuntimeError("Missing required node in blackboard");
  }

  sub_ = node_->create_subscription<std_msgs::msg::Bool>(
    "/person_detected", 10,
    [this](const std_msgs::msg::Bool::SharedPtr msg) {
      person_detected_ = msg->data;
    });
}

BT::PortsList IsPersonDetectedCondition::providedPorts()
{
  return {};
}

BT::NodeStatus IsPersonDetectedCondition::tick()
{
  if (person_detected_) {
    person_detected_ = false; // reset para el siguiente cliente
    return BT::NodeStatus::SUCCESS;
  }
  return BT::NodeStatus::FAILURE;
}

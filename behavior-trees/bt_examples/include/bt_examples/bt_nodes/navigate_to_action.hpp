#ifndef BT_EXAMPLES__BT_NODES__NAVIGATE_TO_ACTION_HPP_
#define BT_EXAMPLES__BT_NODES__NAVIGATE_TO_ACTION_HPP_

#include <behaviortree_cpp/action_node.h>
#include <rclcpp/rclcpp.hpp>
#include <nav2_msgs/action/navigate_to_pose.hpp>
#include <rclcpp_action/rclcpp_action.hpp>

class NavigateToAction : public BT::StatefulActionNode {
public:
  NavigateToAction(
    const std::string & name,
    const BT::NodeConfiguration & config);

  static BT::PortsList providedPorts();
  BT::NodeStatus onStart() override;
  BT::NodeStatus onRunning() override;
  void onHalted() override;

private:
  rclcpp::Node::SharedPtr node_;

  rclcpp_action::Client<nav2_msgs::action::NavigateToPose>::SharedPtr action_client_;
  std::shared_future<rclcpp_action::ClientGoalHandle<nav2_msgs::action::NavigateToPose>::SharedPtr>
  goal_handle_future_;

  double goal_x_;
  double goal_y_;

  bool goal_sent_;
  bool result_received_;
  rclcpp_action::ResultCode result_code_;

  void resultCallback(
    const rclcpp_action::ClientGoalHandle<nav2_msgs::action::NavigateToPose>::WrappedResult & result);
};

#endif  // BT_EXAMPLES__BT_NODES__NAVIGATE_TO_ACTION_HPP_

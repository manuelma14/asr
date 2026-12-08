#include "bt_examples/bt_nodes/navigate_to_action.hpp"
#include <nav2_msgs/action/navigate_to_pose.hpp>
#include <rclcpp_action/rclcpp_action.hpp>

NavigateToAction::NavigateToAction(const std::string & name, const BT::NodeConfiguration & config)
: BT::StatefulActionNode(name, config),
  goal_sent_(false),
  result_received_(false)
{
  if (!config.blackboard->get("node", node_)) {
    throw BT::RuntimeError("Missing required node in blackboard");
  }

  action_client_ = rclcpp_action::create_client<nav2_msgs::action::NavigateToPose>(node_,
    "navigate_to_pose");
}

BT::PortsList NavigateToAction::providedPorts()
{
  return {
    BT::InputPort<double>("goal_x", 0.0, "Goal X coordinate in map frame"),
    BT::InputPort<double>("goal_y", 0.0, "Goal Y coordinate in map frame"),
  };
}

BT::NodeStatus NavigateToAction::onStart()
{
  if (!getInput("goal_x", goal_x_) || !getInput("goal_y", goal_y_)) {
    RCLCPP_ERROR(node_->get_logger(), "NavigateToAction: missing goal parameters");
    return BT::NodeStatus::FAILURE;
  }

  RCLCPP_INFO(node_->get_logger(),
              "NavigateTo: going to (%.2f, %.2f)",
              goal_x_, goal_y_);

  goal_sent_ = false;
  result_received_ = false;
  return BT::NodeStatus::RUNNING;
}

BT::NodeStatus NavigateToAction::onRunning()
{
  if (!action_client_->wait_for_action_server(std::chrono::seconds(1))) {
    RCLCPP_WARN(node_->get_logger(), "Waiting for navigate_to_pose action server...");
    return BT::NodeStatus::RUNNING;
  }

  if (!goal_sent_) {
    nav2_msgs::action::NavigateToPose::Goal goal;
    goal.pose.header.frame_id = "map";
    goal.pose.header.stamp = node_->now();
    goal.pose.pose.position.x = goal_x_;
    goal.pose.pose.position.y = goal_y_;
    goal.pose.pose.position.z = 0.0;
    goal.pose.pose.orientation.w = 1.0;

    auto send_goal_options =
      rclcpp_action::Client<nav2_msgs::action::NavigateToPose>::SendGoalOptions();
    send_goal_options.result_callback = std::bind(&NavigateToAction::resultCallback, this,
      std::placeholders::_1);

    goal_handle_future_ = action_client_->async_send_goal(goal, send_goal_options);
    goal_sent_ = true;
    RCLCPP_INFO(node_->get_logger(), "Sent NavigateToPose goal to (%.2f, %.2f)", goal_x_, goal_y_);
    return BT::NodeStatus::RUNNING;
  }

  if (result_received_) {
    if (result_code_ == rclcpp_action::ResultCode::SUCCEEDED) {
      RCLCPP_INFO(node_->get_logger(), "NavigateTo: goal reached!");
      return BT::NodeStatus::SUCCESS;
    } else {
      RCLCPP_ERROR(node_->get_logger(), "NavigateTo: failed to reach goal (code: %d)",
                   static_cast<int>(result_code_));
      return BT::NodeStatus::FAILURE;
    }
  }

  return BT::NodeStatus::RUNNING;
}

void NavigateToAction::onHalted()
{
  if (goal_sent_ && !result_received_) {
    if (goal_handle_future_.valid()) {
      try {
        auto goal_handle = goal_handle_future_.get();
        if (goal_handle) {
          action_client_->async_cancel_goal(goal_handle);
          RCLCPP_WARN(node_->get_logger(), "NavigateTo: goal cancelled");
        }
      } catch (...) {
      }
    }
  }
}

void NavigateToAction::resultCallback(
  const rclcpp_action::ClientGoalHandle<nav2_msgs::action::NavigateToPose>::WrappedResult & result)
{
  result_code_ = result.code;
  result_received_ = true;
}

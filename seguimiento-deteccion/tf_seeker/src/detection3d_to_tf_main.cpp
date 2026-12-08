#include "rclcpp/rclcpp.hpp"

#include "tf_seeker/Detection3DToTf.hpp"

int main(int argc, char * argv[])
{
  rclcpp::init(argc, argv);

  auto node = std::make_shared<tf_seeker::Detection3DToTf>();

  rclcpp::spin(node);

  rclcpp::shutdown();
  return 0;
}

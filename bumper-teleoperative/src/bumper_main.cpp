// calco de la clase dada en ch2_examples:

#include "rclcpp/rclcpp.hpp"
#include "practica2/BumperNode.hpp"

int
main(int argc, char * argv[])
{
  rclcpp::init(argc, argv);

  auto node = std::make_shared<BumperNode>();

  rclcpp::spin(node); // aisla el nodo mientras esta funcionando

  rclcpp::shutdown(); // libera el nodo
  return 0;
}

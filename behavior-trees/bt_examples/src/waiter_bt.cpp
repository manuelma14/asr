#include <rclcpp/rclcpp.hpp>
#include <behaviortree_cpp/bt_factory.h>
#include <behaviortree_cpp/loggers/bt_cout_logger.h>
#include <ament_index_cpp/get_package_share_directory.hpp>
#include "hri_client/hri_client.hpp"
#include "bt_examples/bt_nodes/bt_node_registration.hpp"

int main(int argc, char ** argv)
{
  rclcpp::init(argc, argv);
  auto node = std::make_shared<rclcpp::Node>("waiter_bt");

  // Crear el cliente HRI
  auto hri_client = std::make_shared<HRIClient>(node.get());

  // Esperar a que los servicios HRI estén disponibles
  RCLCPP_INFO(node->get_logger(), "Waiting for HRI services...");
  if (!hri_client->wait_for_services(std::chrono::seconds(10))) {
    RCLCPP_ERROR(node->get_logger(), "HRI services not available. Exiting.");
    rclcpp::shutdown();
    return 1;
  }
  RCLCPP_INFO(node->get_logger(), "HRI services ready!");

  // Registrar nodos
  BT::BehaviorTreeFactory factory;
  register_bt_nodes(factory);

  // Blackboard con recursos compartidos
  auto blackboard = BT::Blackboard::create();
  blackboard->set("node", node);
  blackboard->set("hri_client", hri_client);

  // Cargar árbol XML
  std::string package_share_dir = ament_index_cpp::get_package_share_directory("bt_examples");
  std::string tree_path = package_share_dir + "/config/waiter_tree.xml";

  auto tree = factory.createTreeFromFile(tree_path, blackboard);

  // Logger para depuración
  BT::StdCoutLogger logger(tree);

  RCLCPP_INFO(node->get_logger(), "Waiter robot started. Waiting for clients...");
  RCLCPP_INFO(node->get_logger(), "Publish 'true' to /person_detected to simulate a client.");

  // Bucle principal a 10 Hz — el camarero nunca termina
  rclcpp::Rate rate(10);
  while (rclcpp::ok()) {
    rclcpp::spin_some(node);
    tree.tickOnce();
    rate.sleep();
  }

  rclcpp::shutdown();
  return 0;
}

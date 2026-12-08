# PRÁCTICA 5: ROBOT CAMARERO – MISIÓN CON BEHAVIOR TREES
##### Realizado por Manuel Martínez Arranz (m.martineza.2024@alumnos.urjc.es)
## Accesos directos a la práctica
Para facilitar la corrección, aquí están los archivos principales modificados en esta práctica:
* [Behaviour Tree del camarero (XML)](bt_examples/config/waiter_tree.xml)
* [Registro de los nodos del BT (bt_node_registration.cpp)](bt_examples/src/bt_nodes/bt_node_registration.cpp)
* [Nodo principal del camarero (waiter_bt.cpp)](bt_examples/src/waiter_bt.cpp)
* [Acción de navegación con Nav2 (navigate_to_action.cpp)](bt_examples/src/bt_nodes/navigate_to_action.cpp)
* [Condición de detección del cliente (is_person_detected_condition.cpp)](bt_examples/src/bt_nodes/is_person_detected_condition.cpp)
> [!IMPORTANT]
> Instalación necesaria de dependencias!
> ``` console
> pip install openai-whisper --break-system-packages
> pip install huggingface_hub --break-system-packages
> pip install transformers==4.44.0 --break-system-packages
> pip install "torch==2.4.0" --force-reinstall --break-system-packages
> pip install "numpy==1.26.4" --force-reinstall --break-system-packages
> pip install "numba==0.59.0" --break-system-packages
> ```
Para ejecutar el ejemplo de clase usaremos:
``` console
cd ~/asr_ws
source install/setup.bash
ros2 launch simple_hri local_simple_hri.launch.py
```
``` console
cd ~/asr_ws
source install/setup.bash
ros2 launch bt_examples drink_order_bt_example.launch.py
```
## Compilación y ejecución
### Terminal 1: simulación
``` console
cd asr_ws
colcon build --symlink-install
source install/setup.bash
ros2 launch kobuki simulation.launch.py
```
### Terminal 2: Nav2
``` console
cd asr_ws
colcon build --packages-select nav2_example --symlink-install
source install/setup.bash
ros2 launch kobuki navigation_sim.launch.py
```
### Terminal 3: HRI
``` console
cd asr_ws
source install/setup.bash
ros2 launch simple_hri local_simple_hri.launch.py
```
### Terminal 4: waiter_bt
``` console
cd prasr_ws
colcon build --packages-select bt_examples
source install/setup.bash
ros2 run bt_examples waiter_bt
```
> [!WARNING]
> Aquello que vamos a implementar!
### Terminal 5: detección persona
``` console
ros2 topic pub /person_detected std_msgs/msg/Bool "data: true" --once
```
## Paso 1: Preparación del entorno y capacidad de navegación
Al igual que en la práctica anterior, debemos comprobar que el láser y la odomotería funcionan correctamente, y que el robot dispone de un mapa y la capacidad de navegación (Nav2).
### Coordenadas de ubicaciones relevantes
> [!TIP]
> `ros2 topic echo /amcl_pose` estima la posición actual del robot mediante `2D Pose Estimate`.

Espera inicial (posición inicial al cargar el mapa):
<img width="1862" height="869" alt="image" src="https://github.com/user-attachments/assets/f02213d7-32f6-4c91-a666-5268984217b6" />
``` console
manuelma@pc:~/asr_ws$ ros2 topic echo /amcl_pose
header:
  stamp:
    sec: 14
    nanosec: 400000000
  frame_id: map
pose:
  pose:
    position:
      x: 0.0
      y: 0.0
      z: 0.0
```
Cliente (en frente de la mesa):
<img width="1862" height="869" alt="image" src="https://github.com/user-attachments/assets/9194da02-1b07-49e1-ae49-05a31c9c84ff" />
``` console
manuelma@pc:~/asr_ws$ ros2 topic echo /amcl_pose
header:
  stamp:
    sec: 105
    nanosec: 0
  frame_id: map
pose:
  pose:
    position:
      x: 4.9007371177707775
      y: 0.21151195462558922
      z: 0.0
```
Cocina (en frente de los fuegos):
<img width="1838" height="837" alt="image" src="https://github.com/user-attachments/assets/a684b857-016f-4c15-8090-502c6c3c50ef" />
``` console
manuelma@pc:~/asr_ws$ ros2 topic echo /amcl_pose
header:
  stamp:
    sec: 198
    nanosec: 0
  frame_id: map
pose:
  pose:
    position:
      x: 7.5447627778636255
      y: -3.236024392543516
      z: 0.0
```
> [!NOTE]
> Guardaremos estas posiciones, ya que implementaremos un nodo BT llamado `NavigateTo`que nos permitirá desplazarnos a unas coordenadas concretas, que serán simplemente indicadas en el `Tree`.
## Paso 2: Capacidad de diálogo y detección de presencia
### Detección de presencia
Usaremos la opción 1, en la que se publicará de manera sintética en un `topic` la "presencia" de una persona mediante: `ros2 topic pub /person_detected std_msgs/Bool "data: true" --once`. Nos basaremos en el nodo dado `is_battery_low_condition` para realizar el código.
#### is_person_detected_condition.[hpp/cpp]
``` c++
#ifndef BT_EXAMPLES__BT_NODES__IS_PERSON_DETECTED_CONDITION_HPP_
#define BT_EXAMPLES__BT_NODES__IS_PERSON_DETECTED_CONDITION_HPP_

#include <behaviortree_cpp/condition_node.h>
#include <rclcpp/rclcpp.hpp>
#include <std_msgs/msg/bool.hpp>

class IsPersonDetectedCondition : public BT::ConditionNode {
public:
  IsPersonDetectedCondition(const std::string& name, const BT::NodeConfiguration& config);

  static BT::PortsList providedPorts();
  BT::NodeStatus tick() override;

private:
  rclcpp::Node::SharedPtr node_;
  rclcpp::Subscription<std_msgs::msg::Bool>::SharedPtr sub_;
  bool person_detected_ = false;
};

#endif  // BT_EXAMPLES__BT_NODES__IS_PERSON_DETECTED_CONDITION_HPP_
```
``` c++
#include "bt_examples/bt_nodes/is_person_detected_condition.hpp"

IsPersonDetectedCondition::IsPersonDetectedCondition(
  const std::string& name,
  const BT::NodeConfiguration& config)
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

BT::PortsList IsPersonDetectedCondition::providedPorts() {
  return {};
}

BT::NodeStatus IsPersonDetectedCondition::tick() {
  if (person_detected_) {
    person_detected_ = false; // reset para el siguiente cliente
    return BT::NodeStatus::SUCCESS;
  }
  return BT::NodeStatus::FAILURE;
}
```
### Capacidad de hablar y tomar un pedido
Usaremos los ejemplos proporcionados en los archivos: `listen_text_client_action`, `say_text_client_action`, `extract_info_client_action`.
### Capacidad de navegación
Implementaremos un nodo llamada `navigate_to_action`. Nos basaremos en `return_to_charger_action` para realizar el código.
``` c++
#ifndef BT_EXAMPLES__BT_NODES__NAVIGATE_TO_ACTION_HPP_
#define BT_EXAMPLES__BT_NODES__NAVIGATE_TO_ACTION_HPP_

#include <behaviortree_cpp/action_node.h>
#include <rclcpp/rclcpp.hpp>
#include <nav2_msgs/action/navigate_to_pose.hpp>
#include <rclcpp_action/rclcpp_action.hpp>

class NavigateToAction : public BT::StatefulActionNode {
public:
  NavigateToAction(const std::string& name,
                   const BT::NodeConfiguration& config);

  static BT::PortsList providedPorts();
  BT::NodeStatus onStart() override;
  BT::NodeStatus onRunning() override;
  void onHalted() override;

private:
  rclcpp::Node::SharedPtr node_;

  rclcpp_action::Client<nav2_msgs::action::NavigateToPose>::SharedPtr action_client_;
  std::shared_future<rclcpp_action::ClientGoalHandle<nav2_msgs::action::NavigateToPose>::SharedPtr> goal_handle_future_;

  double goal_x_;
  double goal_y_;

  bool goal_sent_;
  bool result_received_;
  rclcpp_action::ResultCode result_code_;

  void resultCallback(const rclcpp_action::ClientGoalHandle<nav2_msgs::action::NavigateToPose>::WrappedResult & result);
};

#endif  // BT_EXAMPLES__BT_NODES__NAVIGATE_TO_ACTION_HPP_
```
``` c++
#include "bt_examples/bt_nodes/navigate_to_action.hpp"
#include <nav2_msgs/action/navigate_to_pose.hpp>
#include <rclcpp_action/rclcpp_action.hpp>

NavigateToAction::NavigateToAction(const std::string& name, const BT::NodeConfiguration& config)
  : BT::StatefulActionNode(name, config),
    goal_sent_(false),
    result_received_(false)
{
  if (!config.blackboard->get("node", node_)) {
    throw BT::RuntimeError("Missing required node in blackboard");
  }

  action_client_ = rclcpp_action::create_client<nav2_msgs::action::NavigateToPose>(node_, "navigate_to_pose");
}

BT::PortsList NavigateToAction::providedPorts() {
  return {
    BT::InputPort<double>("goal_x", 0.0, "Goal X coordinate in map frame"),
    BT::InputPort<double>("goal_y", 0.0, "Goal Y coordinate in map frame"),
  };
}

BT::NodeStatus NavigateToAction::onStart() {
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

BT::NodeStatus NavigateToAction::onRunning() {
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

    auto send_goal_options = rclcpp_action::Client<nav2_msgs::action::NavigateToPose>::SendGoalOptions();
    send_goal_options.result_callback = std::bind(&NavigateToAction::resultCallback, this, std::placeholders::_1);

    goal_handle_future_ = action_client_->async_send_goal(goal, send_goal_options);
    goal_sent_ = true;
    RCLCPP_INFO(node_->get_logger(), "Sent NavigateToPose goal to (%.2f, %.2f)", goal_x_, goal_y_);
    return BT::NodeStatus::RUNNING;
  }

  if (result_received_) {
    if (result_code_ == rclcpp_action::ResultCode::SUCCEEDED) {
      RCLCPP_INFO(node_->get_logger(), "NavigateTo: goal reached!");
      return BT::NodeStatus::SUCCESS;
    } 
    else {
      RCLCPP_ERROR(node_->get_logger(), "NavigateTo: failed to reach goal (code: %d)",
                   static_cast<int>(result_code_));
      return BT::NodeStatus::FAILURE;
    }
  }

  return BT::NodeStatus::RUNNING;
}

void NavigateToAction::onHalted() {
  if (goal_sent_ && !result_received_) {
    if (goal_handle_future_.valid()) {
      try {
        auto goal_handle = goal_handle_future_.get();
        if (goal_handle) {
          action_client_->async_cancel_goal(goal_handle);
          RCLCPP_WARN(node_->get_logger(), "NavigateTo: goal cancelled");
        }
      } catch (...) {}
    }
  }
}

void NavigateToAction::resultCallback(
  const rclcpp_action::ClientGoalHandle<nav2_msgs::action::NavigateToPose>::WrappedResult & result)
{
  result_code_ = result.code;
  result_received_ = true;
}
```
### Modificaciones necesarias
> [!IMPORTANT]
> Será necesario modificar el archivo `bt_node_registration.cpp` añadiendo las siguientes líneas:
```c++
#include <behaviortree_cpp/bt_factory.h>
#include "bt_examples/bt_nodes/navigate_to_action.hpp"
#include "bt_examples/bt_nodes/is_person_detected_condition.hpp"
void register_bt_nodes(BT::BehaviorTreeFactory& factory) {
  factory.registerNodeType<NavigateToAction>("NavigateTo");
  factory.registerNodeType<IsPersonDetectedCondition>("IsPersonDetected");
  // [...]
}
```
En el CMake:
``` cmake
add_library(bt_nodes SHARED
  src/bt_nodes/navigate_to_action.cpp
  src/bt_nodes/is_person_detected_condition.cpp
)
# Waiter BT
add_executable(waiter_bt src/waiter_bt.cpp)
target_link_libraries(waiter_bt
  bt_nodes
  rclcpp::rclcpp
  ament_index_cpp::ament_index_cpp
  behaviortree_cpp::behaviortree_cpp
  hri_client::hri_client
)
# Install executables
install(TARGETS
  waiter_bt
  DESTINATION lib/${PROJECT_NAME}
)
```

## Paso 3: Behavior Tree completo de la misión
Basandonos en el ejemplo proporcionado `drink_order_client_tree.xml` y con la ayuda de `Groot2` realizaremos nuestro árbol llamado `waiter_tree.xml`.
``` xml
<?xml version="1.0" encoding="UTF-8"?>
<root BTCPP_format="4"
      main_tree_to_execute="WaiterRobotTree">
      
  <BehaviorTree ID="WaiterRobotTree">
    <Sequence name="CicloCompletoCamarero">
      
      <!-- PASO 1: Esperar a que llegue un cliente -->
      <IsPersonDetected name="DetectarCliente"/>
      
      <!-- PASO 2: Ir a la zona del cliente -->
      <NavigateTo name="IrAlCliente" 
                  goal_x="4.9007371177707775" 
                  goal_y="0.21151195462558922"/>
      
      <!-- PASO 3: Tomar la bebida -->
      <SayTextClient name="PreguntarBebida" text="¡Hola! ¿Qué le pongo para beber?"/>
      <RetryUntilSuccessful num_attempts="-1" name="BucleBebida">
        <Sequence name="IntentoBebida">
          <ListenTextClient name="EscucharBebida" recognized_text="{raw_order_bebida}"/>
          <ExtractInfoClient name="ExtraerBebida" interest="bebida" full_text="{raw_order_bebida}" extracted_info="{drink_order}"/>
        </Sequence>
      </RetryUntilSuccessful>
      <SayTextClient name="ConfirmarBebida" text="Perfecto, oído una de {drink_order}."/>

      <!-- PASO 4: Tomar la comida -->
      <SayTextClient name="PreguntarComida" text="¿Y para comer qué desea?"/>
      <RetryUntilSuccessful num_attempts="-1" name="BucleComida">
        <Sequence name="IntentoComida">
          <ListenTextClient name="EscucharComida" recognized_text="{raw_order_comida}"/>
          <ExtractInfoClient name="ExtraerComida" interest="comida" full_text="{raw_order_comida}" extracted_info="{food_order}"/>
        </Sequence>
      </RetryUntilSuccessful>
      <SayTextClient name="ConfirmarComida" text="Muy bien, anotado una de {food_order}. Voy a cocina."/>

      <!-- PASO 5: Navegar a la cocina -->
      <NavigateTo name="IrALaCocina" 
                  goal_x="7.5447627778636255" 
                  goal_y="-3.236024392543516"/>

      <!-- PASO 6: Simular recogida del pedido -->
      <SayTextClient name="PedirACocina" text="Buenas, darme una de {drink_order} y una de {food_order}."/>
      <Sleep msec="5000" name="EsperaPreparacionCocina"/>

      <!-- PASO 7: Volver al cliente y entregar -->
      <NavigateTo name="VolverAlCliente" 
                  goal_x="4.9007371177707775" 
                  goal_y="0.21151195462558922"/>
      <SayTextClient name="EntregarPedido" text="Aquí tiene su {drink_order} y su {food_order}. ¡Que aproveche!"/>
      <Sleep msec="3000" name="SimularEntregaAlimentos"/>

      <!-- PASO 8: Volver al punto de espera -->
      <NavigateTo name="RegresarAInicio" 
                  goal_x="0.0" 
                  goal_y="0.0"/>
      <SayTextClient name="ListoNuevoCliente" text="He vuelto a mi puesto. Esperando nuevo cliente."/>

    </Sequence>
  </BehaviorTree>

  <!-- Description of Node Models (used by Groot) -->
  <TreeNodesModel>
    <Condition ID="IsPersonDetected"/>
    <Action ID="NavigateTo"
            editable="true">
      <input_port name="goal_x"/>
      <input_port name="goal_y"/>
    </Action>
    <Action ID="ExtractInfoClient"
            editable="true">
      <input_port name="interest"/>
      <input_port name="full_text"/>
      <output_port name="extracted_info"/>
    </Action>
    <Action ID="ListenTextClient"
            editable="true">
      <output_port name="recognized_text"/>
    </Action>
    <Action ID="SayTextClient"
            editable="true">
      <input_port name="text"/>
    </Action>
  </TreeNodesModel>
</root>
```
<img width="1920" height="1080" alt="image" src="https://github.com/user-attachments/assets/94cf83dc-394d-4320-8718-c970f152e320" />
A continuación se muestra un ejemplo de ejecución hasta la llegada del cliente (no consigo hacer que reconozca correctamente una palabra en el micro):

[![PRÁCTICA 5: Robot camarero – Misión con Behavior Trees - YouTube](https://res.cloudinary.com/marcomontalbano/image/upload/v1796732635/video_to_markdown/images/youtube--HZ9Cuo2OjPU-c05b58ac6eb4c4700831b2b3070cd403.jpg)](https://www.youtube.com/watch?v=HZ9Cuo2OjPU "PRÁCTICA 5: Robot camarero – Misión con Behavior Trees - YouTube")

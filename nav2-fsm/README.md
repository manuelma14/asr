# PRÁCTICA 4: NAVEGACIÓN CON NAV2 Y PATRULLAJE MEDIANTE FSM
##### Realizado por Manuel Martínez Arranz (m.martineza.2024@alumnos.urjc.es)
## Compilación y ejecución
> [!TIP]
> Recuerda que será necesario hacer `source install/setup.bash` tras ejecutar `colcon build`.
### Lanzar la simulación del kobuki
``` console
cd asr_ws
colcon build --symlink-install
source install/setup.bash
ros2 launch kobuki simulation.launch.py
```
### Lanzar el Nav2
``` console
cd asr_ws
colcon build --packages-select nav2_example --symlink-install
source install/setup.bash
ros2 launch kobuki navigation_sim.launch.py
```
### Lanzar la navegación desarrollada (simple_navegation_app)
> [!NOTE]
> Aquello que implementaremos en esta práctica!
``` console
cd prasr_ws
colcon build --packages-select nav2_example --symlink-install
source install/setup.bash
ros2 run nav2_example simple_navigation_app
```
> [!WARNING]
> Será desarrollado en el entorno `prasr_ws`.
## Paso 1: Preparación del entorno y del robot
Tras la correcta verificación de la simulación, el entorno de RViz2, la identificación de los topics relevantes `scan, odom y cmd_vel` (como hemos realizado en prácticas anteriores) y ejecutar `ros2 run tf2_tools view_frames` podemos comenzar con el desarrollo de la práctica.
## Paso 2: Capacidad de navegación con Nav2
> [!IMPORTANT]
> - Ejecutar `ros2 action list` y verificar la presencia de `/navigate_to_pose`.
> - No será necesario usar `2D Pose Estimate` debido a que partimos de un mapa cargado, si estuviesemos en un entorno real deberíamos correrlo.
> - Verificar el correcto uso de `Nav2 Goal`.
``` console
manuelma@pc:~/asr_ws$ ros2 action list
/assisted_teleop
/backup
/compute_and_track_route
/compute_path_through_poses
/compute_path_to_pose
/compute_route
/dock_robot
/drive_on_heading
/follow_gps_waypoints
/follow_path
/follow_waypoints
/navigate_through_poses
[ /navigate_to_pose ]
/smooth_path
/spin
/undock_robot
/wait
```
### Verificación de los puntos
Previo a empezar a programar debemos verificar que los puntos que vamos a pedir que patrulle no se encuentren en una pared. Para ello usaremos la interfaz de Nav2, en concreto, la opción `Publish Point`.
<img width="1638" height="1020" alt="Captura desde 2026-06-01 19-00-51" src="https://github.com/user-attachments/assets/3952d259-c02f-4f62-a817-33690e5c24ce" />
> [!NOTE]
> Para observar las coordenadas deberemos suscribirnos al topic `/clicked_point` mediante `ros2 topic echo /clicked_point` (podemos encontrar dicho `topic` mediante `ros2 topic list`).
#### Punto 1:
```
manuelma@pc:~/asr_ws$ ros2 topic echo /clicked_point
header:
  stamp:
    sec: 233
    nanosec: 525000000
  frame_id: map
point:
  x: 4.09649133682251
  y: -0.17637404799461365
  z: -0.005340576171875
---
```
#### Punto 2:
```
header:
  stamp:
    sec: 236
    nanosec: 615000000
  frame_id: map
point:
  x: 4.009748935699463
  y: -3.1296286582946777
  z: -0.001434326171875
---
```
#### Punto 3:
```
header:
  stamp:
    sec: 238
    nanosec: 825000000
  frame_id: map
point:
  x: 4.06928825378418
  y: 0.9768509268760681
  z: -0.005340576171875
---
```
#### Punto 4:
```
header:
  stamp:
    sec: 240
    nanosec: 295000000
  frame_id: map
point:
  x: -0.9372496008872986
  y: 0.8683519959449768
  z: -0.005340576171875
---
```
#### Punto 5:
```
header:
  stamp:
    sec: 241
    nanosec: 555000000
  frame_id: map
point:
  x: -6.281887531280518
  y: 0.02882499434053898
  z: 0.00250244140625
---
```
### Lista de waypoints
En el código quedará implementado de la siguiente manera:
``` c++
// simple_navigation_app.hpp
class SimpleNavigationApp : public rclcpp::Node
{
  private:
    std::vector<geometry_msgs::msg::PoseStamped> target_poses_;
    size_t current_waypoint_index_ = 0; // [0,4]
};
```
``` c++
// simple_navigation_app.cpp
SimpleNavigationApp::SimpleNavigationApp()
: Node("simple_navigation_app")
{
  target_poses_.push_back(nav_client_->create_pose_stamped(4.10, -0.18, 0.0));
  target_poses_.push_back(nav_client_->create_pose_stamped(4.01, -3.13, 0.0));
  target_poses_.push_back(nav_client_->create_pose_stamped(4.07, 0.97, 0.0));
  target_poses_.push_back(nav_client_->create_pose_stamped(-0.94, 0.85, 0.0));
  target_poses_.push_back(nav_client_->create_pose_stamped(-6.30, 0.03, 0.0));
  
  current_waypoint_index_ = 0;
}
```
## Paso 3: Misión de patrullaje con FSM
### Estados
``` c++
enum class State {
    START,
    SEND_GOAL,
    NAVIGATING,
    WAIT
  };
  
  // Variable para guardar el estado actual de la FSM
  State current_state_ = State::START;
  rclcpp::Time stop_time_; // para hacer un wait de 5 segundos entre punto y punto
```
### Implementación FSM
``` c++
void SimpleNavigationApp::control_cycle()
{
  switch (current_state_){
    case State::START:
      if (nav_client_->wait_for_action_server(std::chrono::seconds(1))) {
        RCLCPP_INFO(get_logger(), "Servidor disponible, preparado para navegar.");
        current_state_ = State::SEND_GOAL;
      } 
      else {
        RCLCPP_INFO(get_logger(), "Esperando al servidor...");
      }
      break;
    
    case State::SEND_GOAL:
      RCLCPP_INFO(get_logger(), "Enviando objetivo %zu de %zu...", current_waypoint_index_ + 1, target_poses_.size());
      nav_client_->send_goal(target_poses_[current_waypoint_index_]);
      current_state_ = State::NAVIGATING;
      break;
    
    case State::NAVIGATING:
      if (!nav_client_->is_goal_done()) {
        auto feedback = nav_client_->get_feedback();
        if (feedback) {
          RCLCPP_INFO(get_logger(), "Distancia restante: %.2f m", feedback->distance_remaining);
        }
        return; 
      }
      if (nav_client_->was_goal_successful()) {
        RCLCPP_INFO(get_logger(), "Navegación %zu completada con éxito", current_waypoint_index_ + 1);
        
        RCLCPP_INFO(get_logger(), "Iniciando espera en el punto...");
        retry_count_ = 0;
        stop_time_ = this->now();
        
        current_state_ = State::WAIT;
      } 
      else {
        retry_count_++;
        if(retry_count_ <= 3){
          RCLCPP_WARN(get_logger(), "Navegación %zu fallida. Se procede a reintentar.", current_waypoint_index_ + 1);
          current_state_ = State::SEND_GOAL;
        }
        else{
          RCLCPP_ERROR(get_logger(), "Se han agotado los reintentos para el punto %zu.", current_waypoint_index_ + 1);
          retry_count_ = 0;
          current_waypoint_index_ = (current_waypoint_index_ + 1) % target_poses_.size();
          current_state_ = State::SEND_GOAL;
        }
      }
      break;
    
    case State::WAIT:
      if ((this->now() - stop_time_).seconds() >= 5.0) {
        RCLCPP_INFO(get_logger(), "Espera terminada. Yendo al siguiente punto.");
        
        current_waypoint_index_ = (current_waypoint_index_ + 1) % target_poses_.size();
        current_state_ = State::SEND_GOAL;
      }
      break; 
  }
}
```
> [!IMPORTANT]
> - La política de reintentos se encuentra implementada como es específicado en el guión.
> - Tras finalizar el recorrido de los cinco puntos se comienza nuevamente (ciclíco).
``` c++
// reintentos
else {
        retry_count_++;
        if(retry_count_ <= 3){
          RCLCPP_WARN(get_logger(), "Navegación %zu fallida. Se procede a reintentar.", current_waypoint_index_ + 1);
          current_state_ = State::SEND_GOAL;
        }
        else{
          RCLCPP_ERROR(get_logger(), "Se han agotado los reintentos para el punto %zu.", current_waypoint_index_ + 1);
          retry_count_ = 0;
          current_waypoint_index_ = (current_waypoint_index_ + 1) % target_poses_.size();
          current_state_ = State::SEND_GOAL;
        }
      }
```
### Observabilidad
Se añade un `Publisher` que actualiza mediante un `String` el estado de los waypoints (ver en profundidad en el archivo de código). Seguirá la estructura:
``` c++
// .hpp
rclcpp::Publisher<std_msgs::msg::String>::SharedPtr state_publisher_;
```
``` c++
// .cpp
SimpleNavigationApp::SimpleNavigationApp()
: Node("simple_navigation_app")
{
  state_publisher_ = this->create_publisher<std_msgs::msg::String>("/robot_status", 10);
}
void SimpleNavigationApp::control_cycle()
{
  auto status_msg = std_msgs::msg::String();
  switch (current_state_){
    // for each case
    // status_msg.data = "...";
    // state_publisher_->publish(status_msg);
  }
}
```
> [!TIP]
> Recuerda que será necesario hacer `ros2 topic echo /robot_status` para suscribirnos al `topic`.
``` console
manuelma@pc:~/prasr_ws$ ros2 topic echo /robot_status
data: Objetivo 1 alcanzado! Esperando...
---
data: Navegando hacia el waypoint 2
---

```
A continuación se muestra un ejemplo de ejecución de una secuencia de cinco waypoints donde se muestra el funcionamiento y la política de reintentos:

[![PRÁCTICA 4: Navegación con Nav2 y patrullaje mediante FSM - YouTube](https://res.cloudinary.com/marcomontalbano/image/upload/v1796732592/video_to_markdown/images/youtube--F0s836a2W-w-c05b58ac6eb4c4700831b2b3070cd403.jpg)](https://www.youtube.com/watch?v=F0s836a2W-w "PRÁCTICA 4: Navegación con Nav2 y patrullaje mediante FSM - YouTube")

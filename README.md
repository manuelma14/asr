# PRÁCTICA 4: Navegación con Nav2 y patrullaje mediante FSM
## Preparación del entorno y del robot
Tras la correcta verificación de la simulación, el entorno de RViz2, la identificación de los topics relevantes `scan, odom y cmd_vel` (como hemos realizado en prácticas anteriores) y ejecutar `ros2 run tf2_tools view_frames` podemos comenzar con el desarrollo de la práctica.
## Primeros pasos
> [!TIP]
> Recuerda que será necesario hacer `source install/setup.bash` tras ejecutar `colcon build`.
### Lanzar la simulación del kobuki
``` 
cd asr_ws
colcon build --symlink-install
source install/setup.bash
ros2 launch kobuki simulation.launch.py
```
### Lanzar el Nav2
```
cd asr_ws
colcon build --packages-select nav2_example --symlink-install
source install/setup.bash
ros2 launch kobuki navigation_sim.launch.py
```
> [!IMPORTANT]
> - Ejecutar `ros2 action list` y verificar la presencia de `/navigate_to_pose`.
> - No será necesario usar `2D Pose Estimate` debido a que partimos de un mapa cargado, si estuviesemos en un entorno real deberíamos correrlo.
> - Verificar el correcto uso de `Nav2 Goal`.
### Lanzar la simple_navegation_app
> [!NOTE]
> Aquello que implementaremos en esta práctica!
```
cd prasr_ws
colcon build --packages-select nav2_example --symlink-install
source install/setup.bash
ros2 run nav2_example simple_navigation_app
```
> [!WARNING]
> Será desarrollado en el entorno `prasr_ws`.
## Verificación de los puntos
Previo a empezar a programar debemos verificar que los puntos que vamos a pedir que patrulle no se encuentren en una pared. Para ello usaremos la interfaz de Nav2, en concreto, la opción `Publish Point`.

[captura1]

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

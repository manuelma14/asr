# PRÁCTICA 2: TELEOPERACIÓN REACTIVA CON BUMPER (KOBUKI)
##### Realizado por Manuel Martínez Arranz (m.martineza.2024@alumnos.urjc.es)
## COMPETECENCIAS BÁSICAS
Implementar un primer nodo completo basado en un modelo de ejecución reactivo: pulsación de un bumper y temporizador periódico. Busca reforzar el flujo de datos y el diseño dirigido por eventos (callback y timer).
- Identificación de topics relevantes y análisis de tipos de mensajes.
- Implementación de un suscriptor y programación en callbacks.
- Implementación de un publicador de velocidades (`cmd_vel`).
- Diseño de un lazo de control con `timer` a 10Hz.
- Gestión de estado interno mínimo (estado del `bumper`) en un nodo concurrente.
- Representación del diseño mediante un esquema de entradas, salidas y eventos.
## RELACIÓN CON LA PRÁCTICA 1
Se apoya en los conceptos introducidos:
- Modelos de ejecución reactivos y arquitectura dirigida por eventos.
- Nodos como unidad de ejecución en ROS 2.
- Publicación/subscripción y contracts de mensajes.
- Diseño de topics y mensajes como interfaces públicas.
El objetivo es comprender el *pipeline* "evento - estado - control - actuación" y las herramientas de introspección que permiten validarlo.
## OBJETIVOS
Implementar un teleoperador reactivo usando el bumper del Kobuki. Para ello, se implementará un nodo que comience parado y dicho nodo publicará comandos de velocidad según el estado del bumper:
- Si el bumper central está pulsado, el robot avanza.
- Si el bumper central NO está pulsado, el robot se para (salvo que se indique giro).
- Si el bumper izquierdo está pulsado, el robot gira a la izquierda (sin avanzar).
- Si el bumper derecho está pulsado, el robot gira a la derecha (sin avanzar).
### Regla de prioridad
Si hay pulsaciones simultáneas:
- Priorizar el giro lateral frente a avanzar.
- Si el izquierdo y el derecho están pulsados a la vez, el robot debe parar (ni girar ni avanzar).

El nodo nunca debe dejar el robot el robot "sin comando".
## DESARROLLO DE LA PRÁCTICA
### Paso 0: estructura del paquete practica2
Usese `ros2 pkg create [nombre]`.
```
prasr_ws
    └── src
        └── practica2
            ├── include
            |   └── practica2
            |       └── BumperNode.hpp
            ├── src
            |   ├── practica2
            |   |   └── BumperNode.cpp
            |   └── bumper_main.cpp
            ├── CMakeLists.txt
            ├── package.xml
            └── README.md
```
#### ¿Cómo iniciar el entorno?
Si estamos en simulación se necesitan tres terminales:
##### Terminal 1: terminal simulación
En esta terminal correremos la simulación:
``` console
  cd asr_ws
  colcon build --symlink-install # installcolcon
  source install/setup.bash # installbash
  ros2 launch kobuki simulation.launch.py # kobukisimulation
  # alternativa con alias:
  simulation # cd asr_ws && installcolcon && installbash && kobukisimulation
```
##### Terminal 2: terminal en `prasr_ws`
En esta terminal ejecutaremos el paquete correspondiente a la práctica y se nos mostrará la información correspondiente a RCLCPP_INFO:
``` console
  cd prasr_ws
  colcon build --packages-select practica2
  source install/setup.bash
  ros2 run practica2 bumper
```
##### Terminal 3: terminal en `asr_ws`
En esta terminal publicaremos los mensajes de los topics y podremos modificar los parámetros (ver Paso 4):
``` console
  cd asr_ws
  ros2 topic pub /events/bumper kobuki_ros_interfaces/msg/BumperEvent "{bumper: 1, state: 1}" --once
```
### Paso 1: identificar topics y tipos de mensajes
``` console
~/asr_ws$ ros2 topic info /cmd_vel
 Type: geometry_msgs/msg/Twist

~/asr_ws$ ros2 interface show geometry_msgs/msg/Twist
 '...' 
 Vector3  linear
 	float64 x
 	float64 y
 	float64 z
 Vector3  angular
 	float64 x
 	float64 y
 	float64 z

~/asr_ws$ ros2 topic info /events/bumper
 Type: kobuki_ros_interfaces/msg/BumperEvent

~/asr_ws$ ros2 interface show kobuki_ros_interfaces/msg/BumperEvent
 '...'
 # bumper
 uint8 LEFT   = 0
 uint8 CENTER = 1
 uint8 RIGHT  = 2
 
 # state
 uint8 RELEASED = 0
 uint8 PRESSED  = 1
 
 uint8 bumper
 uint8 state
```
> [!IMPORTANT]
> - El topic `cmd_vel` es del tipo `geometry_msgs/msg/Twist` y tiene (vector de dimensión 3 con `double`):
>   - linear (lo que denotaremos `v`): x, y, z (solo es de interés `x`).
>   - angular (lo que denotaremos `w`): x, y, z (solo es de interés `z`).
> - El topic `/events/bumper` es del tipo `kobuki_ros_interfaces/msg/BumperEvent` y tiene (`uint8`, por lo que podemos usar el *placeholder* `%d`):
>   - bumper: left (0), center (1), right (2).
>   - state: released (0), pressed (1).
### Paso 2: subscriptor que muestre cambios del bumper
Se implementa en el nodo un subscriptor al topic del bumper que imprime con RCLCPP_INFO SOLO cuando cambia el estado.

Seguirá el siguiente patrón:
``` c++
publisher_ = this->create_subscription<type>(
    "/topicname",
    int, // (tamaño de la cola)
    std::bind(&Node::node_callback, this, std::placeholders::_1) 
    );
```
La salida tendrá la forma:
``` console
manuelma@pc:~/prasr_ws$ ros2 run practica2 bumper
[INFO] [1770822469.446227393] [bumper_node]: Teleoperación reactiva con bumper inicializada.
[INFO] [1770822506.124477352] [bumper_node]: Bumper central pulsado.
[INFO] [1770822506.124583113] [bumper_node]: BUMPER IZQUIERDO: 0, BUMPER CENTRAL: 1, BUMPER DERECHO: 0.
[INFO] [1770822524.164697971] [bumper_node]: Bumper central libre.
[INFO] [1770822524.164939334] [bumper_node]: BUMPER IZQUIERDO: 0, BUMPER CENTRAL: 0, BUMPER DERECHO: 0.
[INFO] [1770822546.107098713] [bumper_node]: Bumper izquierdo pulsado.
[INFO] [1770822546.107313531] [bumper_node]: BUMPER IZQUIERDO: 1, BUMPER CENTRAL: 0, BUMPER DERECHO: 0.
[INFO] [1770822557.211632225] [bumper_node]: Bumper izquierdo libre.
[INFO] [1770822557.211780403] [bumper_node]: BUMPER IZQUIERDO: 0, BUMPER CENTRAL: 0, BUMPER DERECHO: 0.
[INFO] [1770822572.151473256] [bumper_node]: Bumper derecho pulsado.
[INFO] [1770822572.151677526] [bumper_node]: BUMPER IZQUIERDO: 0, BUMPER CENTRAL: 0, BUMPER DERECHO: 1.
[INFO] [1770822595.281773228] [bumper_node]: Bumper izquierdo pulsado.
[INFO] [1770822595.281904537] [bumper_node]: BUMPER IZQUIERDO: 1, BUMPER CENTRAL: 0, BUMPER DERECHO: 1.
```
### Paso 3: lazo de control con timer a 10Hz
Se implementa en el nodo un temporizador a 10Hz que imprima el estado actual del bumper, aunque no haya eventos nuevos.

Seguirá el siguiente patrón:
``` c++
timer_ = this->create_wall_timer(
    periodo(ms),
    std::bind(&Node::timer_callback, this)
    );
```
La salida tendrá la forma (aunque normalmente se recomienda usar la opción `--once`):
``` console
manuelma@f-l3109-pc10:~/asr_ws$ ros2 topic pub /events/bumper kobuki_ros_interfaces/msg/BumperEvent "{bumper: 1, state: 0}"
publisher: beginning loop
publishing #1: kobuki_ros_interfaces.msg.BumperEvent(bumper=1, state=0)

publishing #2: kobuki_ros_interfaces.msg.BumperEvent(bumper=1, state=0)

publishing #3: kobuki_ros_interfaces.msg.BumperEvent(bumper=1, state=0)

publishing #4: kobuki_ros_interfaces.msg.BumperEvent(bumper=1, state=0)

publishing #5: kobuki_ros_interfaces.msg.BumperEvent(bumper=1, state=0)
```
### Paso 4: generación y publicación de velocidades
Se modifica el lazo de control (`timer_callback`) para que publique las velocidades en `/cmd_vel`.
``` c++
void 
BumperNode::timer_callback()
{
    auto msg = geometry_msgs::msg::Twist();

    double v = get_parameter("v").as_double();
    double w = get_parameter("w").as_double();

    if (bumper_left_pressed_ && !bumper_right_pressed_)
    {
        msg.angular.z = +w; // gira a la izquierda
        msg.linear.x = 0.0;
    }
    else if (bumper_right_pressed_ && !bumper_left_pressed_)
    {
        msg.angular.z = -w; // gira a la derecha
        msg.linear.x = 0.0;
    }
    else if (bumper_center_pressed_)
    {
        msg.linear.x = +v;  // avanza
        msg.angular.z = 0.0;
    }
    else
    {
        msg.linear.x = 0.0; // se detiene
        msg.angular.z = 0.0;
    }

    cmd_pub_->publish(msg);
}
```
`cmd_pub_` tiene la siguiente estructura:
``` c++
publisher_ = this->create_publisher<type>(
    "/topicname",
    int (tamaño de la cola)
    );
```
> [!NOTE]
> En la carpeta `media` se incluye un vídeo donde se muestra que se cumplen las reglas de prioridad establecidas.
#### Parametrización de las velocidades
Como hemos mencionado anteriormente, la velocidad linear la denotaremos como `v` y la velocidad angular como `w`. A continaución, se muestra, como aprendimos en la práctica 1, la modificación de un parámetro en tiempo de ejecución mediante el comando `ros2 param set /[node] [param] [value]`.
``` console
manuelma@pc:~/asr_ws$ ros2 param list /bumper_node
  qos_overrides./parameter_events.publisher.depth
  qos_overrides./parameter_events.publisher.durability
  qos_overrides./parameter_events.publisher.history
  qos_overrides./parameter_events.publisher.reliability
  start_type_description_service
  use_sim_time
  v
  w
manuelma@pc:~/asr_ws$ ros2 param get /bumper_node w
Double value is: 0.5
manuelma@pc:~/asr_ws$ ros2 param set /bumper_node w 1.0
Set parameter successful
```
Para ello ha sido necesario añadir en el constructor del nodo:
``` c++
  declare_parameter<double>("v", 0.2); // m/s
  declare_parameter<double>("w", 0.5); // rad/s
```
Y en el `timer_callback` (publica las velocidades):
``` c++
  double v = get_parameter("v").as_double();
  double w = get_parameter("w").as_double();
```
### Paso 5: esquema de diseño
Previo a `ros2 run practica2 bumper_node` obtenemos los siguientes nodos:
``` console
manuelma@f-l3109-pc10:~/asr_ws$ ros2 node list
  /bridge_gz_ros_camera_depth
  /bridge_gz_ros_camera_image
  /bridge_ros_gz
  /joint_state_publisher
  /robot_state_publisher
```
Al ejecutar el `run` obtenemos la siguiente salida:
``` console
manuelma@f-l3109-pc10:~/asr_ws$ ros2 node list
  /bridge_gz_ros_camera_depth
  /bridge_gz_ros_camera_image
  /bridge_ros_gz
  /bumper_node
  /fake_bumer_node
  /joint_state_publisher
  /robot_state_publisher
```
En profundidad, obtendremos la información relativa al nodo creado:
``` console
manuelma@f-l3109-pc10:~/asr_ws$ ros2 node info /bumper_node
/bumper_node
  Subscribers:
    /events/bumper: kobuki_ros_interfaces/msg/BumperEvent
    /parameter_events: rcl_interfaces/msg/ParameterEvent
  Publishers:
    /cmd_vel: geometry_msgs/msg/Twist
    /parameter_events: rcl_interfaces/msg/ParameterEvent
    /rosout: rcl_interfaces/msg/Log
  Service Servers:
    /bumper_node/describe_parameters: rcl_interfaces/srv/DescribeParameters
    /bumper_node/get_parameter_types: rcl_interfaces/srv/GetParameterTypes
    /bumper_node/get_parameters: rcl_interfaces/srv/GetParameters
    /bumper_node/get_type_description: type_description_interfaces/srv/GetTypeDescription
    /bumper_node/list_parameters: rcl_interfaces/srv/ListParameters
    /bumper_node/set_parameters: rcl_interfaces/srv/SetParameters
    /bumper_node/set_parameters_atomically: rcl_interfaces/srv/SetParametersAtomically
  Service Clients:

  Action Servers:

  Action Clients:
```
![](https://github.com/Docencia-fmrico/bitacora-asr-manuelma14/blob/main/practica2/media/bumper_node.drawio.png)
### Paso extra: test
``` console
manuelma@pc:~/prasr_ws$ colcon test --packages-select practica2
Starting >>> practica2
--- stderr: practica2                   
Errors while running CTest
Output from these tests are in: /home/manuelma/prasr_ws/build/practica2/Testing/Temporary/LastTest.log
Use "--rerun-failed --output-on-failure" to re-run the failed cases verbosely.
---
Finished <<< practica2 [2.80s]	[ with test failures ]

Summary: 1 package finished [3.18s]
  1 package had stderr output: practica2
  1 package had test failures: practica2

manuelma@pc:~/prasr_ws$ ament_uncrustify --reformat .
Code style divergence in file 'src/practica2/include/practica2/BumperNode.hpp': reformatted file
Code style divergence in file 'src/practica2/src/bumper_main.cpp': reformatted file
Code style divergence in file 'src/practica2/src/practica2/BumperNode.cpp': reformatted file
3 files with code style divergence

manuelma@pc:~/prasr_ws$ colcon test --packages-select practica2
Starting >>> practica2
Finished <<< practica2 [2.65s]          

Summary: 1 package finished [3.03s]
```

[![PRÁCTICA 2: teleoperación reactiva con bumper - YouTube](https://res.cloudinary.com/marcomontalbano/image/upload/v1796732527/video_to_markdown/images/youtube--LIRIYVt7_HQ-c05b58ac6eb4c4700831b2b3070cd403.jpg)](https://www.youtube.com/watch?v=LIRIYVt7_HQ "PRÁCTICA 2: teleoperación reactiva con bumper - YouTube")
# PRÁCTICA 1: ENTORNO DE DESARROLLO Y PRIMER SISTEMA ROS 2
##### Realizado por Manuel Martínez Arranz (m.martineza.2024@alumnos.urjc.es)
## OBJETIVOS
Obtener los conocimientos básicos sobre el funcionamiento del entorno de la asignatura, es decir, instalar y comprender correctamente su funcionamiento para ejecutar y observar un sistema robótico básico ya existente.
- Crear y organizar un workspace de ROS 2.
- Activar correctamente el entorno de ROS 2 y del workspace.
- Clonar un repositorio con paquetes ROS 2 en `src`.
- Resolver dependencias con `rosdep`.
- Compilar con `colcon` y comprender la estructura `build/install/log`.
- Lanzar un sistema existente (simulación) y observarlo mediante herramientas de introspección.
- Inspeccionar nodos, topics, tipos de mensajes, frecuencias y parámetros con `ros2cli`.
## Paso 0: verificación de instalación y entorno
Primeramente debemos comprobar que ROS 2 se encuentra instalado en nuestro ordenador, es fácil de comprobar mediante el comando `ros2` (si ya tenemos el `source` activado) en la terminal y para comprobar la versión podemos ejecutar el comando `ls /opt/ros`.
``` console
manuelma@f-l3202-pc24:~$ ls /opt/ros
jazzy
```
Para activar el entorno basta con añadir al archivo `~/.bashrc` la línea: `source /opt/ros/jazzy/setup.bash`. 
> [!TIP]
> Podemos añadir los siguientes `alias` al mismo archivo:
> ``` console
> export ROS_DOMAIN_ID=14 # para evitar errores
> alias killros="pkill -9 f ros"
> alias killgz="pkill -9 f gzclient"
> ```

En caso de errores graves: `ros2 daemon stop/start`.
## Paso 1: creación de un workspace de trabajo
Crearemos un directorio `asr_ws` con la siguiente estructura donde añadiremos la carpeta `src`:
```
└── src
```
## Paso 2: clonación del repositorio del Kobuki
Dentro de la carpeta src realizaremos un `git clone` del repositorio https://github.com/IntelligentRoboticsLabs/ASR-Software. 

La estructura tendrá la siguiente forma:
```
└── src
    └── ASR-Software
        ├── bt_examples
        ├── fsm_examples
        ├── kobuki_robot
        └── README.md
```
Para comprobar si se han incorporado los paquetes usamos el comando `ros2 pkg list`, incluso puede ejecutarse como `ros2 pkg list | grep kobuki`.
## Paso 3: compilación del workspace con colcon
Ahora, compilaremos el workspace con `colcon build --symlink-install` y verificaremos la estructura de nuestro workspace:
```
├── build
├── install
├── log
└── src
```
> [!IMPORTANT]
> En caso de error podemos eliminar de manera completa los directorios build, install y log mediante el comando `rm -rf build install log`.
## Paso 4: activación del workspace
Para activar el entorno de trabajo utilizamos el comando `source install/setup.bash`. 
``` console
manuelma@f-l3202-pc24:~/asr_ws$ source install/setup.bash
```
En este momento hemos completado lo básico de nuestro entorno, tenemos el **underlay** activo (jazzy) y el **overlay** (nuestro workspace personal, que se supersone al underlay).
## Paso 5: lanzamiento de la simulación
Para lanzar una simulación (siempre se trabaja en el directorio raíz `~/asr_ws`): 
``` console
ros2 launch kobuki simulation.launch.py
ros2 launch kobuki simulation.launch.py gui:=false # alternativa sin GUI (equipos con pocos recursos)
ros2 launch kobuki kobuki.launch.py # kobuki real
ros2 launch kobuki navigation_sim.launch.py # navigation ROS 2
```
## Paso 6: análisis del sistema con ros2cli
1. Listar nodos en ejecución.

   Mediante el comando `ros2 node list`.
   ``` console
   manuelma@f-l3202-pc24:~/asr_ws$ ros2 node list
   /bridge_gz_ros_camera_depth
   /bridge_ros_gz
   /joint_state_publisher
   ```
2. Identificar topics relevantes (sensores, odometría, comandos).

   Mediante el comando `ros topic list`.
   ``` console
   manuelma@f-l3202-pc24:~/asr_ws$ ros2 topic list
   /clock
   /cmd_vel
   /events/bumper
   /joint_states
   /odom
   /parameter_events
   /rgbd_camera/camera_info
   /rgbd_camera/depth_image
   /rgbd_camera/depth_image/compressed
   /rgbd_camera/depth_image/compressedDepth
   /rgbd_camera/depth_image/theora
   /rgbd_camera/depth_image/zstd
   /rgbd_camera/image
   /rgbd_camera/image/compressed
   /rgbd_camera/image/compressedDepth
   /rgbd_camera/image/theora
   /rgbd_camera/image/zstd
   /rgbd_camera/points
   /robot_description
   /rosout
   /scan_raw
   /tf
   /tf_static
   ```
![](https://github.com/Docencia-fmrico/bitacora-asr-manuelma14/blob/main/practica_1_manuelma14/media/node%26topic-list.png)
3. Inspeccionar el tipo de mensajes en los topics principales.

   Mediante el comando `ros2 topic type /[topic]`.
   ``` console
   manuelma@f-l3202-pc24:~/asr_ws$ ros2 topic type /cmd_vel
    geometry_msgs/msg/Twist
   ```
   Mediante el comando `ros2 topic info /[topic]` y `ros2 interface show [type]` podemos obtener información más detallada.
   ``` console
   manuelma@f-l3202-pc24:~/asr_ws$ ros2 topic info /cmd_vel
    Type: geometry_msgs/msg/Twist
    Publisher count: 0
    Subscription count: 1
   manuelma@f-l3202-pc24:~/asr_ws$ ros2 interface show geometry_msgs/msg/Twist
    # This expresses velocity in free space broken into its linear and angular parts.
    
    Vector3  linear
    	float64 x
    	float64 y
    	float64 z
    Vector3  angular
    	float64 x
    	float64 y
    	float64 z
   manuelma@f-l3202-pc24:~/asr_ws$ ros2 topic info /events/bumper
    Type: kobuki_ros_interfaces/msg/BumperEvent
    Publisher count: 1
    Subscription count: 0
   manuelma@f-l3202-pc24:~/asr_ws$ ros2 interface show kobuki_ros_interfaces/msg/BumperEvent
    # Provides a bumper event.
    # This message is generated whenever a particular bumper is pressed or released.
    # Note that, despite bumper field on SensorState messages, state field is not a
    # bitmask, but the new state of a single sensor.
    
    # bumper
    uint8 LEFT   = 0
    uint8 CENTER = 1
    uint8 RIGHT  = 2
    
    # state
    uint8 RELEASED = 0
    uint8 PRESSED  = 1
    
    uint8 bumper
    uint8 state
   manuelma@f-l3202-pc24:~/asr_ws$ ros2 topic info /odom
    Type: nav_msgs/msg/Odometry
    Publisher count: 1
    Subscription count: 0
   manuelma@f-l3202-pc24:~/asr_ws$ ros2 topic info /parameter_events 
    Type: rcl_interfaces/msg/ParameterEvent
    Publisher count: 7
    Subscription count: 12
   manuelma@f-l3202-pc24:~/asr_ws$ ros2 topic info /rgbd_camera/image
    Type: sensor_msgs/msg/Image
    Publisher count: 1
    Subscription count: 0
   manuelma@f-l3202-pc24:~/asr_ws$ ros2 topic info /scan_raw
    Type: sensor_msgs/msg/LaserScan
    Publisher count: 1
    Subscription count: 1
   manuelma@f-l3202-pc24:~/asr_ws$ ros2 topic info /tf
    Type: tf2_msgs/msg/TFMessage
    Publisher count: 2
    Subscription count: 0
   ```
4. Observar mensajes en tiempo real en al menos dos topics (sensorial y de estado).

   Mediante el comando `topic echo /[topic] [options]`.
   - Sensorial (láser):
     ``` console
     manuelma@f-l3202-pc24:~/asr_ws$ ros2 topic echo /scan_raw --once
        header:
          stamp:
            sec: 334
            nanosec: 0
          frame_id: laser_link
        angle_min: -1.5707999467849731
        angle_max: 1.5707999467849731
        angle_increment: 0.008750975131988525
        time_increment: 0.0
        scan_time: 0.0
        range_min: 0.17000000178813934
        range_max: 3.5
        ranges:
        - 0.8372160196304321
        - 0.807891845703125
        - 0.8135536909103394
        - 0.8162654638290405
        - 0.8347980976104736
        - 0.8148065209388733
        - 0.8360667824745178
        - 0.8273487091064453
        - 0.8279581665992737
        - 0.8402894735336304
        - 2.174030065536499
        - 2.2031986713409424
        - 2.1919171810150146
        - 2.1759612560272217
        - 2.1766676902770996
        - 2.195904016494751
        - 2.196392297744751
        - 2.2053747177124023
        - 2.19195556640625
        - 2.2049458026885986
        - 2.198843479156494
        - 2.2060039043426514
        - 2.2176575660705566
        - 2.2237660884857178
        - 2.201108455657959
        - 2.227803945541382
        - 2.2316319942474365
        - 2.2293009757995605
        - 2.234053611755371
        - 2.209432601928711
        - 2.239713668823242
        - 2.262136697769165
        - 2.2472665309906006
        - 2.276151657104492
        - 2.27766752243042
        - 2.272932767868042
        - 2.27422833442688
        - 2.2921791076660156
        - 2.299504280090332
        - 2.305201768875122
        - 2.295503616333008
        - 2.3066189289093018
        - 2.3242294788360596
        - 2.326040029525757
        - 2.34334397315979
        - 2.3399558067321777
        - 2.3524084091186523
        - 2.356283187866211
        - 2.3851494789123535
        - 2.3804309368133545
        - 2.396317958831787
        - 2.410269021987915
        - 2.415053129196167
        - 2.429701089859009
        - 2.4286086559295654
        - 2.4370553493499756
        - 2.473069667816162
        - 2.4542462825775146
        - 2.4792118072509766
        - 2.4927279949188232
        - 2.52579665184021
        - 2.535735845565796
        - 2.547971487045288
        - 2.5490221977233887
        - 2.5813119411468506
        - 2.5691463947296143
        - .inf
        - '...'
        intensities:
        - 0.0
        - '...'
        ```
   - Estado (tf):
     ``` console
     manuelma@f-l3202-pc24:~/asr_ws$ ros2 topic echo /tf --once
        transforms:
        - header:
            stamp:
              sec: 380
              nanosec: 80000000
            frame_id: odom
          child_frame_id: base_footprint
          transform:
            translation:
              x: -9.160099363780712e-17
              y: 3.571057036473921e-32
              z: 0.0
            rotation:
              x: 0.0
              y: 0.0
              z: -2.1516430004593218e-16
              w: 1.0
        ---
     ```
5. Medir la frecuencia de publicación de un topic (por ejemplo, odometría o láser).
    Mediante el comando `ros2 topic hz /[topic]`.
    ``` console
    manuelma@f-l3202-pc24:~/asr_ws$ ros2 topic hz /scan_raw
        average rate: 0.879
        	min: 1.110s max: 1.164s std dev: 0.02703s window: 2
        average rate: 0.893
        	min: 1.085s max: 1.164s std dev: 0.03304s window: 3
    ```
6. Localizar el topic de comandos de velocidad y publicar un comando de prueba (si procede según el sistema).
   Como hemos visto antes:
   ``` console
   manuelma@f-l3202-pc24:~/asr_ws$ ros2 topic type /cmd_vel
    geometry_msgs/msg/Twist
   ```
   Por lo que para publicar un comando de prueba usamos: `ros2 topic pub /[topic] [type] "[info]"`
   ```
   ros2 topic pub /cmd_vel geometry_msgs/msg/Twist "{linear: {x: 0.2}, angular: {z: 0.0}}"
   ```
   Para parar el kobuki o hacer que gire basta con modificar x: 0.0 o modificar z: 1.0 (respectivamente). Nótese que el kobuki no puede moverse en dirección vertical.

   Dentro de la carpeta `media` se puede encontrar un vídeo donde se muestra el correcto funcionamiento del comando.
7. Inspeccionar el estado del sistema y visualizar los sensores del robot con RViz2.

   Por último, abriremos el entorno RViz2 mediante el comando `rviz2`.

   Lo principal de este entorno es que debemos modificar el `Fixed Frame` de `map` a `odom`.

   Por otro lado, es importante mencionar que en la pestaña `Add` podemos añadir, por ejemplo, un láser, pues primero debemos añadirlo `By display type` y, luego, `By topic`.
   ![](https://github.com/Docencia-fmrico/bitacora-asr-manuelma14/blob/main/practica_1_manuelma14/media/ambiente-rviz2.png)
## Paso 7: dibujar el diagrama de procesos, nodos, y topics
``` console
manuelma@f-l3109-pc37:~/asr_ws$ ros2 node list
/bridge_gz_ros_camera_depth
/bridge_gz_ros_camera_image
/bridge_ros_gz
/fake_bumer_node
/joint_state_publisher
/robot_state_publisher
manuelma@f-l3109-pc37:~/asr_ws$ ros2 node info /bridge_gz_ros_camera_depth
/bridge_gz_ros_camera_depth
  Subscribers:
    /clock: rosgraph_msgs/msg/Clock
    /parameter_events: rcl_interfaces/msg/ParameterEvent
  Publishers:
    /parameter_events: rcl_interfaces/msg/ParameterEvent
    /rgbd_camera/depth_image: sensor_msgs/msg/Image
    /rgbd_camera/depth_image/compressed: sensor_msgs/msg/CompressedImage
    /rgbd_camera/depth_image/compressedDepth: sensor_msgs/msg/CompressedImage
    /rgbd_camera/depth_image/theora: theora_image_transport/msg/Packet
    /rgbd_camera/depth_image/zstd: sensor_msgs/msg/CompressedImage
    /rosout: rcl_interfaces/msg/Log
  Service Servers:
    /bridge_gz_ros_camera_depth/describe_parameters: rcl_interfaces/srv/DescribeParameters
    /bridge_gz_ros_camera_depth/get_parameter_types: rcl_interfaces/srv/GetParameterTypes
    /bridge_gz_ros_camera_depth/get_parameters: rcl_interfaces/srv/GetParameters
    /bridge_gz_ros_camera_depth/get_type_description: type_description_interfaces/srv/GetTypeDescription
    /bridge_gz_ros_camera_depth/list_parameters: rcl_interfaces/srv/ListParameters
    /bridge_gz_ros_camera_depth/set_parameters: rcl_interfaces/srv/SetParameters
    /bridge_gz_ros_camera_depth/set_parameters_atomically: rcl_interfaces/srv/SetParametersAtomically
  Service Clients:

  Action Servers:

  Action Clients:

manuelma@f-l3109-pc37:~/asr_ws$ ros2 node info /bridge_gz_ros_camera_image
/bridge_gz_ros_camera_image
  Subscribers:
    /clock: rosgraph_msgs/msg/Clock
    /parameter_events: rcl_interfaces/msg/ParameterEvent
  Publishers:
    /parameter_events: rcl_interfaces/msg/ParameterEvent
    /rgbd_camera/image: sensor_msgs/msg/Image
    /rgbd_camera/image/compressed: sensor_msgs/msg/CompressedImage
    /rgbd_camera/image/compressedDepth: sensor_msgs/msg/CompressedImage
    /rgbd_camera/image/theora: theora_image_transport/msg/Packet
    /rgbd_camera/image/zstd: sensor_msgs/msg/CompressedImage
    /rosout: rcl_interfaces/msg/Log
  Service Servers:
    /bridge_gz_ros_camera_image/describe_parameters: rcl_interfaces/srv/DescribeParameters
    /bridge_gz_ros_camera_image/get_parameter_types: rcl_interfaces/srv/GetParameterTypes
    /bridge_gz_ros_camera_image/get_parameters: rcl_interfaces/srv/GetParameters
    /bridge_gz_ros_camera_image/get_type_description: type_description_interfaces/srv/GetTypeDescription
    /bridge_gz_ros_camera_image/list_parameters: rcl_interfaces/srv/ListParameters
    /bridge_gz_ros_camera_image/set_parameters: rcl_interfaces/srv/SetParameters
    /bridge_gz_ros_camera_image/set_parameters_atomically: rcl_interfaces/srv/SetParametersAtomically
  Service Clients:

  Action Servers:

  Action Clients:

manuelma@f-l3109-pc37:~/asr_ws$ ros2 node info /bridge_ros_gz
/bridge_ros_gz
  Subscribers:
    /clock: rosgraph_msgs/msg/Clock
    /cmd_vel: geometry_msgs/msg/Twist
    /parameter_events: rcl_interfaces/msg/ParameterEvent
  Publishers:
    /clock: rosgraph_msgs/msg/Clock
    /joint_states: sensor_msgs/msg/JointState
    /odom: nav_msgs/msg/Odometry
    /parameter_events: rcl_interfaces/msg/ParameterEvent
    /rgbd_camera/camera_info: sensor_msgs/msg/CameraInfo
    /rgbd_camera/points: sensor_msgs/msg/PointCloud2
    /rosout: rcl_interfaces/msg/Log
    /scan_raw: sensor_msgs/msg/LaserScan
    /tf: tf2_msgs/msg/TFMessage
  Service Servers:
    /bridge_ros_gz/describe_parameters: rcl_interfaces/srv/DescribeParameters
    /bridge_ros_gz/get_parameter_types: rcl_interfaces/srv/GetParameterTypes
    /bridge_ros_gz/get_parameters: rcl_interfaces/srv/GetParameters
    /bridge_ros_gz/get_type_description: type_description_interfaces/srv/GetTypeDescription
    /bridge_ros_gz/list_parameters: rcl_interfaces/srv/ListParameters
    /bridge_ros_gz/set_parameters: rcl_interfaces/srv/SetParameters
    /bridge_ros_gz/set_parameters_atomically: rcl_interfaces/srv/SetParametersAtomically
  Service Clients:

  Action Servers:

  Action Clients:

manuelma@f-l3109-pc37:~/asr_ws$ ros2 node info /fake_bumer_node
/fake_bumer_node
  Subscribers:
    /parameter_events: rcl_interfaces/msg/ParameterEvent
    /scan_raw: sensor_msgs/msg/LaserScan
  Publishers:
    /events/bumper: kobuki_ros_interfaces/msg/BumperEvent
    /parameter_events: rcl_interfaces/msg/ParameterEvent
    /rosout: rcl_interfaces/msg/Log
  Service Servers:
    /fake_bumer_node/describe_parameters: rcl_interfaces/srv/DescribeParameters
    /fake_bumer_node/get_parameter_types: rcl_interfaces/srv/GetParameterTypes
    /fake_bumer_node/get_parameters: rcl_interfaces/srv/GetParameters
    /fake_bumer_node/get_type_description: type_description_interfaces/srv/GetTypeDescription
    /fake_bumer_node/list_parameters: rcl_interfaces/srv/ListParameters
    /fake_bumer_node/set_parameters: rcl_interfaces/srv/SetParameters
    /fake_bumer_node/set_parameters_atomically: rcl_interfaces/srv/SetParametersAtomically
  Service Clients:

  Action Servers:

  Action Clients:

manuelma@f-l3109-pc37:~/asr_ws$ ros2 node info /joint_state_publisher
/joint_state_publisher
  Subscribers:
    /clock: rosgraph_msgs/msg/Clock
    /robot_description: std_msgs/msg/String
  Publishers:
    /joint_states: sensor_msgs/msg/JointState
    /parameter_events: rcl_interfaces/msg/ParameterEvent
    /rosout: rcl_interfaces/msg/Log
  Service Servers:
    /joint_state_publisher/describe_parameters: rcl_interfaces/srv/DescribeParameters
    /joint_state_publisher/get_parameter_types: rcl_interfaces/srv/GetParameterTypes
    /joint_state_publisher/get_parameters: rcl_interfaces/srv/GetParameters
    /joint_state_publisher/get_type_description: type_description_interfaces/srv/GetTypeDescription
    /joint_state_publisher/list_parameters: rcl_interfaces/srv/ListParameters
    /joint_state_publisher/set_parameters: rcl_interfaces/srv/SetParameters
    /joint_state_publisher/set_parameters_atomically: rcl_interfaces/srv/SetParametersAtomically
  Service Clients:

  Action Servers:

  Action Clients:

manuelma@f-l3109-pc37:~/asr_ws$ ros2 node info /robot_state_publisher
/robot_state_publisher
  Subscribers:
    /clock: rosgraph_msgs/msg/Clock
    /joint_states: sensor_msgs/msg/JointState
    /parameter_events: rcl_interfaces/msg/ParameterEvent
  Publishers:
    /parameter_events: rcl_interfaces/msg/ParameterEvent
    /robot_description: std_msgs/msg/String
    /rosout: rcl_interfaces/msg/Log
    /tf: tf2_msgs/msg/TFMessage
    /tf_static: tf2_msgs/msg/TFMessage
  Service Servers:
    /robot_state_publisher/describe_parameters: rcl_interfaces/srv/DescribeParameters
    /robot_state_publisher/get_parameter_types: rcl_interfaces/srv/GetParameterTypes
    /robot_state_publisher/get_parameters: rcl_interfaces/srv/GetParameters
    /robot_state_publisher/get_type_description: type_description_interfaces/srv/GetTypeDescription
    /robot_state_publisher/list_parameters: rcl_interfaces/srv/ListParameters
    /robot_state_publisher/set_parameters: rcl_interfaces/srv/SetParameters
    /robot_state_publisher/set_parameters_atomically: rcl_interfaces/srv/SetParametersAtomically
  Service Clients:

  Action Servers:

  Action Clients:

manuelma@f-l3109-pc37:~/asr_ws$ ros2 topic list
/clock
/cmd_vel
/events/bumper
/joint_states
/odom
/parameter_events
/rgbd_camera/camera_info
/rgbd_camera/depth_image
/rgbd_camera/depth_image/compressed
/rgbd_camera/depth_image/compressedDepth
/rgbd_camera/depth_image/theora
/rgbd_camera/depth_image/zstd
/rgbd_camera/image
/rgbd_camera/image/compressed
/rgbd_camera/image/compressedDepth
/rgbd_camera/image/theora
/rgbd_camera/image/zstd
/rgbd_camera/points
/robot_description
/rosout
/scan_raw
/tf
/tf_static
```
Con toda esta información realizaremos el diagrama. A continuación se muestran dos versiones ya que no me decido por cuál se ve más "ordenada".
##### Versión 1:

![](https://github.com/Docencia-fmrico/bitacora-asr-manuelma14/blob/main/practica1/media/asr-diagrama-v1.jpeg)
##### Versión 2: 

![](https://github.com/Docencia-fmrico/bitacora-asr-manuelma14/blob/main/practica1/media/asr-diagrama-v2.jpeg)
## RESUMEN
> [!IMPORTANT]
> Para facilitar el uso de algunos comandos he incluido en `~/.bashrc` los siguientes alias:
> ``` console
> alias installbash="source install/setup.bash"
> alias installcolcon="colcon build --symlink-install"
> alias kobukisimulation="ros2 launch kobuki simulation.launch.py"
> alias simulation="cd asr_ws && installcolcon && installbash && kobukisimulation"
> ```
Por lo que, la secuencia para iniciar el entorno de la asignatura sería la siguiente:
``` console
manuelma@f-l3202-pc24:~$ cd asr_ws
manuelma@f-l3109-pc37:~/asr_ws$ installcolcon
manuelma@f-l3109-pc37:~/asr_ws$ installbash
manuelma@f-l3109-pc37:~/asr_ws$ kobukisimulation
```
O, alternativamente, simplemente: `simulation`.
### COMANDOS
`ros2 <comando> <verbo> [opciones]`
``` console
- ros2 pkg list
- ros2 node list
- ros2 node info [node]
- ros2 topic list
- ros2 topic type [topic]
- ros2 topic info [topic]
- ros2 interface list
- ros2 interface show [type]
- ros2 topic echo [topic] [--once]
- ros2 topic hz [topic]
- ros2 topic pub [topic] [type] "[data]"
```
#### Otros comandos que no hemos llegado a usar:
- Para ejecutar nodos en tiempo real usamos:
   - `ros2 run` se utiliza para ejecutar un único nodo.
   - `ros2 launch` se utiliza para ejecutar uno o varios nodos coordinados mediante un fichero launch.
- Para listar los ficheros launch disponibles en un paquete: `ros2 launch <nombre_del_paquete> --show-args`.
- Para listar los parámetros de un nodo: `ros2 param list <nombre_del_nodo>`.
- Para consultar el valor de un parámetro concreto: `ros2 param get <nombre_del_nodo> <nombre_del_parametro>`.
- Para modificar el valor de un parámetro en tiempo de ejecución: `ros2 param set <nombre_del_nodo> <nombre_del_parametro> <valor>`.

[![PRÁCTICA 1: Entorno de desarrollo y ROS2 - YouTube](https://res.cloudinary.com/marcomontalbano/image/upload/v1796732500/video_to_markdown/images/youtube--7rG_yClvIh0-c05b58ac6eb4c4700831b2b3070cd403.jpg)](https://www.youtube.com/watch?v=7rG_yClvIh0 "PRÁCTICA 1: Entorno de desarrollo y ROS2 - YouTube")

# PRÁCTICA 3: SEGUIMIENTO DE UN OBJETO/PERSONA CON DETECCIONES 2D/3D Y EVITACIÓN CON LÁSER
#### Realizado por Manuel Martínez Arranz (m.martineza.2024@alumnos.urjc.es)
## Competecencias a adquirir
- Diseñar e implementar un sistema robótico capaz de seguir de forma autónoma un objeto/persona detectado con la cámara, mientras evita colisiones con obstáculos detectados mediante un sensor láser.
- Diferenciar la percepción, la decisión y el control.
## Objetivos
- Implementar un robot móvil que siga un objeto detectado con la cámara, manteniéndolo en su campo de visión y aproximándose hasta una distancia de 1-2 metros, al mismo tiempo que evita obstáculos utilizando información de un sensor láser. 
## Paso 1: obstáculo más cercano con láser
- Suscripción a `sensor_msgs/msg/LaserScan`.
- Publicación en `geometry_msgs/msg/PointStamped`.
``` console
manuelma@pc:~/prasr_ws$ ros2 node list
/bridge_gz_ros_camera_depth
/bridge_gz_ros_camera_image
/bridge_ros_gz
/fake_bumer_node
/joint_state_publisher
/obstacle_detector_node
/transform_listener_impl_645eeeb14840
manuelma@pc:~/prasr_ws$ ros2 topic list
/clock
/cmd_vel
/events/bumper
/joint_states
/nearest_obstacle
/obstacle
/odom
/parameter_events
/rgbd_camera/camera_info
/rgbd_camera/depth_image
/rgbd_camera/image
/rgbd_camera/points
/robot_description
/rosout
/scan_raw
/tf
/tf_static
manuelma@pc:~/prasr_ws$ ros2 topic echo /obstacle --once
data: true
---
manuelma@pc:~/prasr_ws$ ros2 topic echo /nearest_obstacle --once
header:
  stamp:
    sec: 664
    nanosec: 600000000
  frame_id: base_link
point:
  x: 0.028404327109456062
  y: -0.8112143278121948
  z: 0.37
---
manuelma@pc:~/prasr_ws$ ros2 topic type /nearest_obstacle 
geometry_msgs/msg/PointStamped
```
## Paso 2: detección 2D de un objeto/persona mediante HSV
Este paso se encuentra completamente implementado en el paquete `camera` de `ch3_examples`. 

En mi caso, simplemente fue necesario eliminar del `CMake` todo lo referente a `yolo_ros` y modificar los siguientes archivos:
### detection3d_hsv.launch.py 
``` python
import os

from ament_index_python.packages import get_package_share_directory

from launch import LaunchDescription
from launch_ros.actions import Node


def generate_launch_description():
    pkg_dir = get_package_share_directory('camera')
    param_file = os.path.join(pkg_dir, 'config', 'params.yaml')

    detector_cmd = Node(package='camera',
                        executable='hsv_filter',
                        output='screen',
                        parameters=[param_file],
                        remappings=[
                          ('input_image', '/rgbd_camera/image'),
                          ('camera_info', '/rgbd_camera/camera_info'),
                          ('output_detection_2d', 'detection_2d'),
                        ])

    convert_2d_3d = Node(package='camera',
                        executable='detection_2d_to_3d_pc2', # previo: executable='detection_2d_to_3d_depth'
                        output='screen',
                        parameters=[param_file],
                        remappings=[
                          # no necesario: ('input_depth', '/rgbd_camera/depth/image_raw'),
                          ('input_detection_2d', 'detection_2d'),
                          ('input_pointcloud', '/rgbd_camera/points'),
                          # no necesario: ('camera_info', '/rgbd_camera/camera_info'),
                          ('output_detection_3d', 'detection_3d'),
                        ])

    ld = LaunchDescription()
    ld.add_action(detector_cmd)
    ld.add_action(convert_2d_3d)

    return ld
```
### params.yaml (ajustado a lo que queremos detectar)
``` yaml
hsv_filter_node:
  ros__parameters:
    use_sim_time: true
    min_h: 95
    max_h: 100
    min_s: 152
    max_s: 255
    min_v: 0
    max_v: 255

detection_to_3d_from_depth_node:
  ros__parameters:
    use_sim_time: true

detection_2d_to_3d_pc2:
  ros__parameters:
    use_sim_time: true
```
![](https://github.com/Docencia-fmrico/bitacora-asr-manuelma14/blob/main/practica3/media/hsv-filter.png)
## Paso 3: detección 3D (y publicación de TF)
A partir de una detección 2D se publicará una detección 3D y una tf asociada al propio objeto. La detección 3D se encuentra realizada en el archivo `DetectionTo3DfromPCNode` en `ch3_examples/camera`. 
``` console
manuelma@pc:~/prasr_ws$ ros2 topic list
/clock
/cmd_vel
/detection_2d
/detection_3d
/events/bumper
/joint_states
/nearest_obstacle
/obstacle
/odom
/parameter_events
/rgbd_camera/camera_info
/rgbd_camera/depth_image
/rgbd_camera/image
/rgbd_camera/points
/robot_description
/rosout
/scan_raw
/tf
/tf_static
manuelma@pc:~/prasr_ws$ ros2 topic echo /detection_2d --once
header:
  stamp:
    sec: 889
    nanosec: 385000000
  frame_id: camera_link
detections:
- header:
    stamp:
      sec: 889
      nanosec: 385000000
    frame_id: camera_link
  results: []
  bbox:
    center:
      position:
        x: 390.74415378138394
        y: 365.10032340783835
      theta: 0.0
    size_x: 368.0
    size_y: 363.0
  id: ''
---
manuelma@pc:~/prasr_ws$ ros2 topic echo /detection_3d --once
header:
  stamp:
    sec: 891
    nanosec: 995000000
  frame_id: camera_link
detections:
- header:
    stamp:
      sec: 891
      nanosec: 995000000
    frame_id: camera_link
  results: []
  bbox:
    center:
      position:
        x: 0.902462363243103
        y: -0.12183933705091476
        z: -0.21689128875732422
      orientation:
        x: 0.0
        y: 0.0
        z: 0.0
        w: 1.0
    size:
      x: 0.0
      y: 0.0
      z: 0.0
  id: ''
---
```
> [!IMPORTANT]
> Simplemente será necesario convertir esta detección en una TF, para ello sustituiremos el nodo TfPublisher de `ch3_examples/tf_seeker` por el nodo llamado `Detection3DToTf`:
### Detection3DToTf.cpp
``` c++
Detection3DToTf::Detection3DToTf()
: Node("detection3d_to_tf")
{
    tf_broadcaster_ = std::make_shared<tf2_ros::TransformBroadcaster>(*this);
    
    detection_sub_ = create_subscription<vision_msgs::msg::Detection3DArray>(
        "detection_3d",
        10,
        std::bind(&Detection3DToTf::detection_callback, this, _1)
    );
}

void
Detection3DToTf::detection_callback(const vision_msgs::msg::Detection3DArray::SharedPtr msg)
{
    if(msg->detections.empty()){
        return;
    }

    const auto & det = msg->detections[0];
    const auto & pos = det.bbox.center.position;
    
    transform_.header.stamp = now();
    transform_.header.frame_id = msg->header.frame_id; // camera_link
    transform_.child_frame_id = "target";

    transform_.transform.translation.x = pos.x;
    transform_.transform.translation.y = pos.y;
    transform_.transform.translation.z = pos.z;

    tf_broadcaster_->sendTransform(transform_);
}
```
## Pasos 4 y 5: control de orientación hacia la detección y control de distancia
Estos pasos se encuentran totalmente implementados en `ch3_examples/tf_seeker` usando una mezcla entre `TFSeekerNode` y `PIDController`.
### TFSeekerNode.cpp 
``` c++
TFSeekerNode::TFSeekerNode()
: Node("tf_seeker"),
  tf_buffer_(),
  tf_listener_(tf_buffer_),
  vlin_pid_(0.0, 1.0, 0.0, 0.7),
  vrot_pid_(0.0, 1.0, 0.3, 1.0)
{
  vel_publisher_ = create_publisher<geometry_msgs::msg::Twist>("/cmd_vel", 10);
  timer_ = create_wall_timer(
    50ms, std::bind(&TFSeekerNode::control_cycle, this));
}

void
TFSeekerNode::control_cycle()
{
  tf2::Stamped<tf2::Transform> bf2target;
  std::string error;

  if (tf_buffer_.canTransform("base_footprint", "target", tf2::TimePointZero, &error)) {
    auto bf2target_msg = tf_buffer_.lookupTransform(
      "base_footprint", "target", tf2::TimePointZero);

    tf2::fromMsg(bf2target_msg, bf2target);

    double x = bf2target.getOrigin().x();
    double y = bf2target.getOrigin().y();

    double angle = atan2(y, x);
    double dist = sqrt(x * x + y * y);

    double vel_rot = std::clamp(vrot_pid_.get_output(angle), -2.0, 2.0);
    double vel_lin = std::clamp(vlin_pid_.get_output(dist - 1.0), -1.0, 1.0);

    geometry_msgs::msg::Twist twist;
    twist.linear.x = vel_lin;
    twist.angular.z = vel_rot;

    vel_publisher_->publish(twist);

    if (fabs(angle) < 0.2 && dist < 1.3) {
      RCLCPP_INFO(get_logger(), "Pew Pew Madafakas");
    }
  } 
  else { // única novedad: si no hay una transformada girar hasta encontrarla
    geometry_msgs::msg::Twist twist;
    twist.linear.x = 0.0;
    twist.angular.z = 0.5;
    vel_publisher_->publish(twist);
  }
}
```
## Paso 6: evitación con el obstáculo más cercano
Implementaremos una base similar al `VFFVectors` de https://github.com/fmrico/book_ros2/tree/rolling/br2_vff_avoidance.
``` c++
void
TFSeekerNode::control_cycle()
{
  tf2::Stamped<tf2::Transform> bf2target;
  tf2::Stamped<tf2::Transform> bf2obs;
  std::string error;

  geometry_msgs::msg::Twist twist;
  twist.linear.x = 0.0;
  twist.angular.z = 0.5;

  if (tf_buffer_.canTransform("base_footprint", "nearest_obstacle", tf2::TimePointZero, &error)) {
    auto bf2obs_msg = tf_buffer_.lookupTransform(
      "base_footprint", "nearest_obstacle", tf2::TimePointZero);
    
    auto dt = (this->now() - rclcpp::Time(bf2obs_msg.header.stamp)).seconds();
    if (dt < 0.2) {
      tf2::fromMsg(bf2obs_msg, bf2obs);

      double x = bf2obs.getOrigin().x();
      double y = bf2obs.getOrigin().y();

      double dist = sqrt(x * x + y * y);
      double ang = atan2(y, x);
      
      const double OBSTACLE_DISTANCE = 1.0;

      double att_x = OBSTACLE_DISTANCE;
      double att_y = 0.0;

      double rep_x = 0.0;
      double rep_y = 0.0;

      if (dist < OBSTACLE_DISTANCE) {
        double opposite = ang + M_PI;
        double comp_dist = OBSTACLE_DISTANCE - dist;

        rep_x = std::cos(opposite) * comp_dist;
        rep_y = std::sin(opposite) * comp_dist;
      }

      double res_x = att_x + rep_x;
      double res_y = att_y + rep_y;

      // Dirección y módulo
      double vff_angle = atan2(res_y, res_x);
      double vff_mod = sqrt(res_x*res_x + res_y*res_y);

      geometry_msgs::msg::Twist vff_twist;
      vff_twist.linear.x  = std::clamp(vff_mod, 0.0, 0.30);
      vff_twist.angular.z = std::clamp(vff_angle, -0.5, 0.5);

      vel_publisher_->publish(vff_twist);
      return;
    }
  }

  if (tf_buffer_.canTransform("base_footprint", "target", tf2::TimePointZero, &error)) {
    auto bf2target_msg = tf_buffer_.lookupTransform(
      "base_footprint", "target", tf2::TimePointZero);
    
    auto dt = (this->now() - rclcpp::Time(bf2target_msg.header.stamp)).seconds();
    if (dt > 0.2) {
      vel_publisher_->publish(twist);
      return;
    }

    tf2::fromMsg(bf2target_msg, bf2target);

    double x_target = bf2target.getOrigin().x();
    double y_target = bf2target.getOrigin().y();

    double angle_target = atan2(y_target, x_target);
    double dist_target = sqrt(x_target * x_target + y_target * y_target);

    double vel_rot_target = std::clamp(vrot_pid_.get_output(angle_target), -2.0, 2.0);
    double vel_lin_target = std::clamp(vlin_pid_.get_output(dist_target - 1.0), -1.0, 1.0);

    twist.linear.x = vel_lin_target;
    twist.angular.z = vel_rot_target;
  } 
  vel_publisher_->publish(twist);
}
```
![](https://github.com/Docencia-fmrico/bitacora-asr-manuelma14/blob/main/practica3/media/nearest-obstacle-tf.png)
> [!NOTE]
> En el vídeo se puede ver el funcionamiento, aunque no estoy del todo satisfecho.
## Compilación y funcionamiento
### Terminal 1: simulación
``` console
  cd asr_ws
  colcon build --symlink-install
  installbash # alias
  kobukisimulation # alias
```
### Terminal 2: láser
``` console
  cd prasr_ws
  colcon build --packages-select laser
  installbash
  ros2 launch laser laser.launch.py
```
### Terminal 3: cámara
``` console
  cd prasr_ws
  colcon build --packages-select camera
  installbash
  ros2 launch camera detection3d_hsv.launch.py
```
### Terminal 4: tf_seeker
``` console
  cd prasr_ws
  colcon build --packages-select tf_seeker
  installbash
  ros2 launch tf_seeker seeker.launch.py
```
## Vídeo evitación 

[![PRÁCTICA 3: evitacion obstaculo - YouTube](https://res.cloudinary.com/marcomontalbano/image/upload/v1796732550/video_to_markdown/images/youtube--mtBP9e3f6b0-c05b58ac6eb4c4700831b2b3070cd403.jpg)](https://www.youtube.com/watch?v=mtBP9e3f6b0 "PRÁCTICA 3: evitacion obstaculo - YouTube")

## Vídeo general

[![PRÁCTICA 3: tf seeker - YouTube](https://res.cloudinary.com/marcomontalbano/image/upload/v1796732570/video_to_markdown/images/youtube--TMwnX19x7qM-c05b58ac6eb4c4700831b2b3070cd403.jpg)](https://www.youtube.com/watch?v=TMwnX19x7qM "PRÁCTICA 3: tf seeker - YouTube")

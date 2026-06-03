# PRÁCTICA 5: Robot camarero – Misión con Behavior Trees
##### Realizado por Manuel Martínez Arranz (m.martineza.2024@alumnos.urjc.es)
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
Usaremos la opción 1, en la que se publicará de manera sintética en un `topic` la "presencia" de una persona mediante: `ros2 topic pub /person_detected std_msgs/Bool "data: true" --once`.

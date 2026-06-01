# PRÁCTICA 4: Navegación con Nav2 y patrullaje mediante FSM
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
### Lanzar la simple_navegation_app
> [!IMPORTANT]
> Aquello que implementaremos en esta práctica!
```
cd prasr_ws
colcon build --packages-select nav2_example --symlink-install
source install/setup.bash
ros2 run nav2_example simple_navigation_app
```
> [!NOTE]
> Será desarrollado en el entorno `prasr_ws`.
## Verificación de los puntos
Previo a empezar a programar debemos verificar que los puntos que vamos a pedir que patrulle no se encuentren en una pared. Para ello usaremos la interfaz de Nav2, en concreto, la opción `Publish Point`.
[captura1]
> [!NOTE]
> Para observar las coordenadas deberemos suscribirnos al topic `/clicked_point` mediante `ros2 topic echo /clicked_point` (podemos encontrar dicho `topic` mediante `ros2 topic list`).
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

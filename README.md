# PRÁCTICA 5: 
> [!IMPORTANT]
> Instalación necesaria de dependencias!
```
pip install openai-whisper --break-system-packages
pip install huggingface_hub --break-system-packages
pip install transformers==4.44.0 --break-system-packages
pip install "torch==2.4.0" --force-reinstall --break-system-packages
pip install "numpy==1.26.4" --force-reinstall --break-system-packages
pip install "numba==0.59.0" --break-system-packages
```
```
cd ~/asr_ws
source install/setup.bash
ros2 launch simple_hri local_simple_hri.launch.py
```
```
cd ~/asr_ws
source install/setup.bash
ros2 launch bt_examples drink_order_bt_example.launch.py
```

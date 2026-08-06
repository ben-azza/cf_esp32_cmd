# Crazyflie 2.0 + ESP32 — Button-Triggered Autonomous Flight (ROS2 / micro-ROS)

Autonomous mission where a physical button on an **ESP32** toggles a **Crazyflie 2.0** drone between takeoff and landing, with an onboard LED reflecting the drone's flight state — all coordinated through **ROS2 Jazzy** and **micro-ROS** over WiFi.

## Mission Behavior

| Button press | Drone action | LED |
|---|---|---|
| 1st | Takeoff to 0.2 m, position hold | Turns ON after takeoff |
| 2nd | Landing | Turns OFF after landing |
| 3rd | Takeoff again | Turns ON |
| 4th | Landing | Turns OFF |

The button toggles state indefinitely — each press alternates between takeoff and landing.

## Architecture

```
ROS2 orchestrator node (crazyflie_py)
        │
        ├── 2.4GHz radio (Crazyradio PA) ──► Crazyflie 2.0 + Flow Deck v2
        │
        ├── Subscribes to /esp32/button_press (std_msgs/Empty)
        └── Publishes to  /esp32/led_cmd      (std_msgs/Bool)
                    │
              micro-ROS agent (WiFi / UDP4, port 8888)
                    │
                  ESP32 ──► BOOT button (GPIO0) publishes button events
                        └─► LED (GPIO2) reflects flight state
```

Both the button and the LED are handled by a single ESP32 node acting as both **publisher** (button events) and **subscriber** (LED commands).

## Hardware Requirements

- Crazyflie 2.0 + Flow Deck v2
- Crazyradio PA dongle (firmware up to date)
- ESP32 (WROOM-32 or equivalent)
- PC running Ubuntu 24.04, connected to the **same WiFi router** as the ESP32
  (⚠️ mobile hotspots often enable client isolation and will block device-to-device communication — use a real router/access point)

## Software Requirements

- ROS2 Jazzy
- PlatformIO
- Python 3.12

---

## 1. System Setup

```bash
sudo apt update
sudo apt install ros-jazzy-desktop python3-colcon-common-extensions python3-rosdep -y
sudo apt install libusb-1.0-0-dev git cmake python3-pip python3-vcstool -y
```

**USB permissions (Crazyradio):**
```bash
sudo groupadd plugdev
sudo usermod -a -G plugdev $USER
cat << 'EOF' | sudo tee /etc/udev/rules.d/99-crazyradio.rules
SUBSYSTEM=="usb", ATTRS{idVendor}=="1915", ATTRS{idProduct}=="7777", MODE="0664", GROUP="plugdev"
SUBSYSTEM=="usb", ATTRS{idVendor}=="1915", ATTRS{idProduct}=="0101", MODE="0664", GROUP="plugdev"
EOF
sudo udevadm control --reload-rules
sudo udevadm trigger
newgrp plugdev
```

## 2. ROS2 Workspace

```bash
mkdir -p ~/crazyflie/ros2_ws/src
cd ~/crazyflie/ros2_ws/src
git clone https://github.com/IMRCLab/crazyswarm2.git --recursive
git clone -b jazzy https://github.com/micro-ROS/micro_ros_setup.git
# + custom package cf_led_mission
```

**Build:**
```bash
cd ~/crazyflie/ros2_ws
rosdep update
rosdep install --from-paths src --ignore-src -y
colcon build --symlink-install
source install/setup.bash
```

## 3. micro-ROS Agent

```bash
cd ~/crazyflie/ros2_ws
ros2 run micro_ros_setup create_agent_ws.sh
ros2 run micro_ros_setup build_agent.sh
source install/local_setup.bash
colcon build --symlink-install
source install/setup.bash
echo "source ~/crazyflie/ros2_ws/install/setup.bash" >> ~/.bashrc
```

## 4. ESP32 Firmware (PlatformIO, WiFi transport)

`platformio.ini`:
```ini
[env:esp32dev]
platform = espressif32
board = esp32dev
framework = arduino
board_microros_distro = humble
board_microros_transport = wifi
lib_deps =
    https://github.com/micro-ROS/micro_ros_platformio
monitor_speed = 115200
```

Set your WiFi SSID/password and the PC's IP (`agent_ip`) at the top of `src/main.cpp`, then:
```bash
cd ~/crazyflie/esp32_led_firmware
rm -rf .pio
pio run -t upload
```

## 5. Crazyradio Firmware Update (if needed)

Required if you get the error `does not support broadcast communication`:
```bash
cd ~/crazyradio-firmware
python3 usbtools/launchBootloader.py
python3 usbtools/nrfbootload.py flash cradio-pa-0.53.bin
```

---

## Running the Project (2–3 terminals)

**Terminal 1 — micro-ROS agent (WiFi/UDP):**
```bash
source ~/crazyflie/ros2_ws/install/setup.bash
ros2 run micro_ros_agent micro_ros_agent udp4 --port 8888
```

**Terminal 2 — Sanity checks (optional, no drone needed):**
```bash
source ~/crazyflie/ros2_ws/install/setup.bash
ros2 topic list
ros2 topic echo /esp32/button_press          # press the ESP32 button, watch for events
ros2 topic pub /esp32/led_cmd std_msgs/msg/Bool "{data: true}" --once   # manual LED test
```

**Terminal 3 — Full mission (drone armed and ready):**
```bash
source ~/crazyflie/ros2_ws/install/setup.bash
ros2 launch cf_led_mission mission_launch.py
```

---

## Topics Reference

| Topic | Type | Publisher | Subscriber |
|---|---|---|---|
| `/esp32/button_press` | `std_msgs/msg/Empty` | ESP32 | ROS2 mission node |
| `/esp32/led_cmd` | `std_msgs/msg/Bool` | ROS2 mission node | ESP32 |

## Repository Structure

```
ros2_ws/
├── src/
│   ├── crazyswarm2/            # dependency (Bitcraze)
│   ├── micro_ros_setup/        # dependency (micro-ROS)
│   └── cf_led_mission/         # custom package
│       ├── cf_led_mission/mission_node.py
│       ├── launch/mission_launch.py
│       └── config/crazyflies.yaml
esp32_led_firmware/
├── platformio.ini
└── src/main.cpp
```

## Author

Mohamed Yessine Ben Azza — INSAT, Industrial Computing and Automation (IIA)

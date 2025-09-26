# RC Receiver 

## Purpose / Function Overview
This feature enables communication between a Futaba 10J RC controller and a ROS2-based robot.

- **Arduino Mega firmware** reads SBUS signals from the Futaba receiver.  
- The firmware serializes channel data into JSON and sends it to the Jetson (or PC) over UART.  
- On the Jetson, the **`rc_receiver_node`** parses the JSON stream into a custom ROS2 message (`rc_receiver/msg/Radio`).  
- The **`radio_to_cmdvel_node`** converts RC joystick channels into `cmd_vel` velocity commands, allowing manual teleoperation.  

## Hardware Setup
- **Controller**: Futaba 10J + SBUS-compatible receiver  
- **MCU**: Arduino Mega 2560 
- **Jetson / PC**: Runs ROS2 nodes (tested on ROS2 Humble) 

**Wiring:**  
- SBUS OUT (receiver) → Arduino Mega `RX1 (Pin 19)`  
- Arduino Mega `TX0` (Serial) → Jetson/PC `USB`  
- GND between receiver, Arduino, and Jetson must be common  

## Software Setup
1. **Firmware (Arduino Mega)**  
   - Located in `firmware/rc_sender.cpp`  

   The firmware reads SBUS frames and streams JSON packets at ~50 Hz over USB serial.  

2. **ROS2 Packages**  
   - **rc_receiver** package  
     - `rc_receiver_node.cpp`: Reads JSON frames from Arduino over serial, publishes `/rc_channels` (`rc_receiver/msg/Radio`)  
     - `radio_to_cmdvel_node.cpp`: Subscribes to `/rc_channels`, converts RC input to `/cmd_vel`  

   - **Dependencies:**  
     - `nlohmann_json`  
     - `geometry_msgs`  
     - `rclcpp`  

3. **ROS2 Message Definition (`rc_receiver/msg/Radio.msg`)**  
   ```text
   int32 ch1
   int32 ch2
   int32 ch3
   int32 ch4
   int32 ch5
   int32 ch6
   int32 ch7
   int32 ch8
   int32 ch9
   int32 ch10
   bool failsafe
   bool lost_frame

## Usage Steps

### Upload Arduino Firmware
- Flash `rc_sender.cpp` to the Arduino Mega  


### Run ROS2 Nodes on Jetson/PC
- Launch `rc_receiver_node` with the correct serial port:  
```bash
ros2 run rc_receiver rc_receiver_node /dev/ttyACM0
```
- Launch `radio_to_cmdvel_node`:  
```bash
ros2 run rc_receiver radio_to_cmdvel_node
```

### Check Data Flow

- Inspect raw RC channels:
```bash
ros2 topic echo /rc_channels
```
- Check velocity commands:
```bash
ros2 topic echo /cmd_vel
```

### Control the Robot

**Default mapping:**

- **Channel 2 (Right Stick Vertical)** → `linear.x` (forward/backward)  
- **Channel 4 (Right Stick Horizontal)** → `angular.z` (rotation)  

## Known Issues / Limitations

- **Serial framing:** JSON parsing may fail if bytes are corrupted; node discards incomplete frames, but warnings may appear.  
- **Channel mapping:** Only ch2 and ch4 → `cmd_vel`. Other channels are ignored but available in `/rc_channels`.  
- **Fixed ranges:** Min/center/max values are tuned for Futaba 10J defaults. Adjust `min_in_`, `max_in_`, `center_` in `radio_to_cmdvel_node.cpp` if using other RC systems.  
- **Failsafe:** Flags `failsafe` and `lost_frame` exist but are not yet used in `radio_to_cmdvel_node`. Consider stopping the robot on failsafe.  
- **Baud rate:** Arduino Mega uses 115200 baud for serial JSON output; ROS node must match.  

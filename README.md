# Autonomous Warehouse Delivery Robot (ROS 2 + Gazebo Harmonic + C++)

An end-to-end autonomous warehouse mobile robot simulation built with **ROS 2**, **Gazebo Harmonic**, **Nav2**, and **C++ (`rclcpp`)**. The robot maps and localizes inside a custom warehouse world, navigates a multi-waypoint delivery route, and executes a live **low-battery safety interrupt** to cancel its mission and return to the charging dock.

## Features
* **Single-Command Bringup:** `full_warehouse.launch.xml` launches Gazebo Harmonic, Nav2 (`bringup_launch.py`), RViz2 with a saved layout (`warehouse.rviz`), automatic AMCL `/initialpose` publishing, and the C++ `mission_manager_node`.
* **Autonomous Multi-Waypoint Navigation (C++):** Uses `nav2_msgs::action::NavigateToPose` to drive a 3-waypoint warehouse loop (`Pickup -> Drop-off -> Home`).
* **Low-Battery Safety Interrupt:** Subscribes to `/battery_state` (`std_msgs/msg/Float32`). When battery drops to `<= 20%`, the robot cancels its active goal, waits 500 ms for Nav2 to clear the previous goal cleanly, and returns to the Home charging dock `(-5.6, 17.2)`.
* **SLAM & Localization:** Pre-mapped warehouse (`warehouse_map.yaml`) with `map_server` and `amcl` localization.

## Package Structure

```warehouse_ws/
├── README.md
├── .gitignore
└── src/
    ├── warehouse_description/
    │   └── urdf/
    │       └── warehouse_bot.urdf.xacro
    ├── warehouse_gazebo/
    │   ├── CMakeLists.txt
    │   ├── package.xml
    │   ├── include/
    │   │   └── sin.launch.xml
    │   ├── launch/
    │   │   └── sim.launch.xml
    │   ├── maps/
    │   │   ├── warehouse_map.pgm
    │   │   └── warehouse_map.yaml
    │   ├── rviz/
    │   │   └── warehouse.rviz
    │   └── worlds/
    │       └── warehouse.sdf
    └── warehouse_mission/
        ├── CMakeLists.txt
        ├── package.xml
        ├── launch/
        │   └── full_warehouse.launch.xml
        ├── rviz/
        │   └── warehouse.rviz
        └── src/
            ├── battery_monitor_node.cpp
            ├── heartbeat_node.cpp
            ├── mission_manager_node.cpp
            └── launch/
                └── mission.launch.xml
                ```

* `warehouse_description` — Robot URDF/Xacro model and sensor definitions.
* `warehouse_gazebo` — Gazebo Harmonic warehouse world, saved map (`warehouse_map.yaml`), and `sim.launch.xml` bridge setup.
* `warehouse_mission` — C++ `mission_manager_node`, `battery_monitor_node`, `heartbeat_node`, `full_warehouse.launch.xml`, and `warehouse.rviz`.

## Build & Run
```bash
cd ~/warehouse_ws
colcon build --symlink-install
source install/setup.bash
ros2 launch warehouse_mission full_warehouse.launch.xml
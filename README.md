# Autonomous Warehouse Robot (ROS 2)

A simulated robot that visits points in a warehouse, returns to its dock when the battery is low, and resumes its route after charging. Built with ROS 2, Nav2, Gazebo and C++.

<!-- Add your demo here: ![Demo](docs/demo.gif) -->

## Features

- **Waypoint missions** using Nav2’s `NavigateToPose` action.
- **Low-battery return:** at 20% or below, the robot leaves its route and drives to the dock.
- **Resume after charging:** at 80% or above, it continues from the unfinished waypoint.
- **Simulated pickup and delivery:** waits 5 seconds to load and deliver (nothing is physically carried).
- **Retry:** if Nav2 is not ready, or a goal is rejected or fails, it tries again.
Goals are retried up to 3 times. Dock retries have no limit.
- **Configurable route:** waypoints are loaded from a YAML file.
- **Custom simulation:** URDF/Xacro robot with 2D LiDAR and IMU.


## How it works

```mermaid
flowchart TD
    B["/battery_state"] --> M[mission_manager_node]
    Y[waypoints.yaml] --> M
    M -->|NavigateToPose| N[Nav2 + AMCL]
    N -->|/cmd_vel| R[ros_gz_bridge]
    R --> G[Gazebo]
    G -->|/scan, /odom, /tf| R
    R --> N
```

| Package | Contents |
|---|---|
| `warehouse_description` | Robot model and sensors |
| `warehouse_gazebo` | World, map, simulation launch, topic bridge |
| `warehouse_mission` | Mission manager, battery nodes, launch, waypoints |

## Requirements

- Ubuntu 24.04
- ROS 2 Lyrical (built from source on 24.04)
- Gazebo Harmonic (`ros_gz` built against Harmonic)
- Nav2, `ros_gz`, `xacro`, `robot_state_publisher`, RViz2

## Build and run

```bash
mkdir -p ~/warehouse_ws && cd ~/warehouse_ws
git clone https://github.com/vaishnavbhosale/autonomous-warehouse-robot-ros2.git .
# Source your ROS 2 workspace first
colcon build
source install/setup.bash
ros2 launch warehouse_mission full_warehouse.launch.xml
```

## Test low battery and resume

While the robot is driving, in a second terminal (after sourcing):

```bash
ros2 topic pub --once /battery_state std_msgs/msg/Float32 "{data: 15.0}"
```

After it reaches the dock:

```bash
ros2 topic pub --once /battery_state std_msgs/msg/Float32 "{data: 90.0}"
```

`heartbeat_node` only drains the battery, so do not run it during this test.

## Change the route

Edit `src/warehouse_mission/config/waypoints.yaml`, then build again.

## Known limitations

- Simulation only; battery and charging are simulated.
- The robot does not pick up or carry objects.
- The dock position is written in the code.
- The initial pose is still sent after a fixed 8 second delay.
- The IMU is not yet fused with odometry.

## Roadmap

- [ ] Retry limit
- [ ] Dock position in YAML
- [ ] IMU and odometry fusion with `robot_localization`
- [ ] Automated tests
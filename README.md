# Autonomous Warehouse Delivery Robot

A simulated differential-drive robot that drives a waypoint delivery route in a warehouse and returns to its dock when the battery is low. Built with ROS 2, Nav2, Gazebo and C++.

<!-- Add a demo GIF here: ![Demo](docs/demo.gif) -->

## Features

- **Waypoint missions:** a C++ node sends three goals in sequence through Nav2’s `NavigateToPose` action.
- **Low-battery interrupt:** at 20% or below, the active goal is cancelled and the robot heads back to the dock.
- **Localization on a saved map:** `map_server` and AMCL.
- **Custom simulation:** URDF/Xacro robot with 2D LiDAR and IMU in a warehouse world.

## Architecture

```mermaid
flowchart TD
    B["/battery_state"] --> M[mission_manager_node]
    M -->|NavigateToPose| N[Nav2 + AMCL]
    N -->|/cmd_vel| R[ros_gz_bridge]
    R --> G[Gazebo]
    G -->|/scan, /odom, /tf| R
    R --> N
```

| Package | Contents |
|---|---|
| `warehouse_description` | Robot model and sensors |
| `warehouse_gazebo` | World, saved map, simulation launch and topic bridge |
| `warehouse_mission` | Mission manager, battery nodes, full launch and RViz layout |

## Requirements

- Ubuntu 24.04
- ROS 2 Lyrical (on 24.04 this is not the primary platform, so expect to build from source)
- Gazebo Harmonic (Lyrical’s default pairing is Jetty, so `ros_gz` must be built against Harmonic)
- Nav2, `ros_gz`, `xacro`, `robot_state_publisher`, RViz2

## Build and run

```bash
mkdir -p ~/warehouse_ws && cd ~/warehouse_ws
git clone https://github.com/vaishnavbhosale/autonomous-warehouse-robot-ros2.git .
# Source your ROS 2 Lyrical workspace (with Nav2 and ros_gz) first
colcon build --symlink-install
source install/setup.bash
ros2 launch warehouse_mission full_warehouse.launch.xml
```

The mission starts about 12 seconds after launch.

## Test the low-battery interrupt

While the robot is driving, in a second terminal:

```bash
source ~/warehouse_ws/install/setup.bash
ros2 topic pub --once /battery_state std_msgs/msg/Float32 "{data: 15.0}"
```

Or simulate a gradual drain (2.5% per second):

```bash
ros2 run warehouse_mission heartbeat_node
```

## Route

| Step | Position (x, y) in `map` |
|---|---|
| Start / dock | (-5.6, 17.2) |
| Waypoint 1 | (-5.6, 17.2) |
| Waypoint 2 | (-8.5, 16.0) |
| Waypoint 3 | (-6.0, 14.0) |

## Problems solved

- **`/cmd_vel` type mismatch:** Nav2 published `TwistStamped`, so the bridge mapping was updated to match.
- **Goal cancellation timing:** added a 500 ms delay between cancelling and sending the dock goal.
- **AMCL initial pose:** published automatically from the launch file.

## Known limitations

- Simulation only; battery level is a simulated percentage.
- Startup relies on fixed delays.
- A failed waypoint stops the mission.
- The IMU is simulated but not yet fused with odometry.

## Roadmap

- [ ] Event-based cancellation and startup checks
- [ ] Waypoints loaded from a YAML file
- [ ] Retry and recovery for failed goals
- [ ] IMU and odometry fusion with `robot_localization`
- [ ] Automated tests and CI

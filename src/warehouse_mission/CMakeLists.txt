cmake_minimum_required(VERSION 3.20)
project(warehouse_mission)

if(CMAKE_COMPILER_IS_GNUCXX OR CMAKE_CXX_COMPILER_ID MATCHES "Clang")
  add_compile_options(-Wall -Wextra -Wpedantic)
endif()

find_package(ament_cmake REQUIRED)
find_package(rclcpp REQUIRED)
find_package(std_msgs REQUIRED)
find_package(rclcpp_action REQUIRED)
find_package(nav2_msgs REQUIRED)

add_executable(heartbeat_node src/heartbeat_node.cpp)
target_link_libraries(heartbeat_node PUBLIC
  rclcpp::rclcpp
  std_msgs::std_msgs__rosidl_typesupport_cpp
)

add_executable(battery_monitor_node src/battery_monitor_node.cpp)
target_link_libraries(battery_monitor_node PUBLIC
  rclcpp::rclcpp
  std_msgs::std_msgs__rosidl_typesupport_cpp
)

add_executable(mission_manager_node src/mission_manager_node.cpp)
target_link_libraries(mission_manager_node PUBLIC
  rclcpp::rclcpp
  rclcpp_action::rclcpp_action
  nav2_msgs::nav2_msgs__rosidl_typesupport_cpp
  std_msgs::std_msgs__rosidl_typesupport_cpp
)

install(TARGETS
  heartbeat_node
  battery_monitor_node
  mission_manager_node
  DESTINATION lib/${PROJECT_NAME}
)

install(DIRECTORY launch rviz config
  DESTINATION share/${PROJECT_NAME}
)

ament_package()
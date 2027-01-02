#include <memory>
#include "rclcpp/rclcpp.hpp"
#include "std_msgs/msg/float32.hpp"

class BatteryMonitorNode : public rclcpp::Node
{
public:
  BatteryMonitorNode() : Node("battery_monitor_node")
  {
    threshold_ = this->declare_parameter<double>("low_threshold", 20.0);  // NEW

    subscription_ = this->create_subscription<std_msgs::msg::Float32>(
      "/battery_state",
      10,
      std::bind(&BatteryMonitorNode::battery_callback, this, std::placeholders::_1));

    RCLCPP_INFO(this->get_logger(), "Battery Monitor listening on /battery_state...");
  }

private:
  void battery_callback(const std_msgs::msg::Float32::SharedPtr msg)
  {
    if (msg->data <= threshold_) {  // CHANGED
      RCLCPP_WARN(this->get_logger(), "LOW BATTERY (%.1f%%)! Return to dock!", msg->data);
    } else {
      RCLCPP_INFO(this->get_logger(), "Battery OK: %.1f%%", msg->data);
    }
  }

  double threshold_;  // NEW
  rclcpp::Subscription<std_msgs::msg::Float32>::SharedPtr subscription_;
};

int main(int argc, char * argv[])
{
  rclcpp::init(argc, argv);
  rclcpp::spin(std::make_shared<BatteryMonitorNode>());
  rclcpp::shutdown();
  return 0;
}

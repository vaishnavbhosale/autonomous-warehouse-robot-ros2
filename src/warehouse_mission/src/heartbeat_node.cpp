#include <chrono>
#include <memory>
#include "rclcpp/rclcpp.hpp"
#include "std_msgs/msg/float32.hpp"

using namespace std::chrono_literals;

class HeartbeatNode : public rclcpp::Node
{
public:
  HeartbeatNode()
  : Node("heartbeat_node"), battery_(100.0f)
  {
    publisher_ = this->create_publisher<std_msgs::msg::Float32>("/battery_state", 10);

    timer_ = this->create_wall_timer(
      1000ms,
      std::bind(&HeartbeatNode::timer_callback, this));

    RCLCPP_INFO(this->get_logger(), "Battery publisher started on /battery_state!");
  }

private:
  void timer_callback()
  {
    auto message = std_msgs::msg::Float32();
    message.data = battery_;

    publisher_->publish(message);
    RCLCPP_INFO(this->get_logger(), "Published battery: %.1f%%", message.data);

    if (battery_ > 0.0f) {
      battery_ -= 2.5f;
    }
  }

  rclcpp::Publisher<std_msgs::msg::Float32>::SharedPtr publisher_;
  rclcpp::TimerBase::SharedPtr timer_;
  float battery_;
};

int main(int argc, char * argv[])
{
  rclcpp::init(argc, argv);
  rclcpp::spin(std::make_shared<HeartbeatNode>());
  rclcpp::shutdown();
  return 0;
}
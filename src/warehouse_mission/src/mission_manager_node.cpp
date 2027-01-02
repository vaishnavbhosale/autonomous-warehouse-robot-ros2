#include <memory>
#include <chrono>
#include <vector>
#include <utility>
#include "rclcpp/rclcpp.hpp"
#include "rclcpp_action/rclcpp_action.hpp"
#include "nav2_msgs/action/navigate_to_pose.hpp"
#include "std_msgs/msg/float32.hpp"

class MissionManagerNode : public rclcpp::Node
{
public:
  using NavigateToPose = nav2_msgs::action::NavigateToPose;
  using GoalHandleNav = rclcpp_action::ClientGoalHandle<NavigateToPose>;

  MissionManagerNode() : Node("mission_manager_node")
  {
    auto xs = declare_parameter<std::vector<double>>("waypoints_x", {-8.5, -6.0});
    auto ys = declare_parameter<std::vector<double>>("waypoints_y", {16.0, 14.0});

    for (size_t i = 0; i < xs.size() && i < ys.size(); i++) {
      waypoints_.push_back({xs[i], ys[i]});
    }

    client_ = rclcpp_action::create_client<NavigateToPose>(this, "navigate_to_pose");

    battery_sub_ = this->create_subscription<std_msgs::msg::Float32>(
      "/battery_state",
      10,
      std::bind(&MissionManagerNode::battery_callback, this, std::placeholders::_1));

    timer_ = this->create_wall_timer(
      std::chrono::seconds(2),
      std::bind(&MissionManagerNode::send_goal, this));
  }

  void battery_callback(const std_msgs::msg::Float32::SharedPtr msg)
  {
    if (msg->data <= 20.0f && !returning_home_) {
      returning_home_ = true;
      if (work_timer_) {
        work_timer_->cancel();
      }
      RCLCPP_WARN(
        this->get_logger(),
        "LOW BATTERY (%.1f%%)! Aborting route and returning to Home dock!",
        msg->data);
      client_->async_cancel_all_goals();

      home_timer_ = this->create_wall_timer(
        std::chrono::milliseconds(500),
        [this]() {
          home_timer_->cancel();
          send_home_goal();
        });
    }

    if (msg->data >= 80.0f && docked_) {
      docked_ = false;
      returning_home_ = false;
      if (current_index_ < waypoints_.size() && !failed_) {  // NEW
        RCLCPP_INFO(this->get_logger(), "Charged. Going back to work.");
        timer_->reset();
      }
    }
  }

  void send_home_goal()
  {
    if (!client_->action_server_is_ready()) {
      home_timer_->reset();
      return;
    }

    auto goal_msg = NavigateToPose::Goal();
    goal_msg.pose.header.frame_id = "map";
    goal_msg.pose.header.stamp = this->now();
    goal_msg.pose.pose.position.x = -5.6;
    goal_msg.pose.pose.position.y = 17.2;
    goal_msg.pose.pose.orientation.w = 1.0;

    auto options = rclcpp_action::Client<NavigateToPose>::SendGoalOptions();

    options.goal_response_callback = [this](GoalHandleNav::SharedPtr handle) {
      if (!handle) {
        home_timer_->reset();
      }
    };

    options.result_callback = [this](const GoalHandleNav::WrappedResult & result) {
      if (result.code == rclcpp_action::ResultCode::SUCCEEDED) {
        RCLCPP_INFO(this->get_logger(), "Reached Home charging dock safely!");
        docked_ = true;
      } else {
        RCLCPP_WARN(this->get_logger(), "Could not reach dock. Trying again.");
        home_timer_->reset();
      }
    };

    client_->async_send_goal(goal_msg, options);
  }

  void send_goal()
  {
    if (returning_home_) {
      timer_->cancel();
      return;
    }

    if (!client_->action_server_is_ready()) {
      RCLCPP_INFO(this->get_logger(), "Waiting for Nav2...");
      timer_->reset();
      return;
    }
    timer_->cancel();

    auto [x, y] = waypoints_[current_index_];

    auto goal_msg = NavigateToPose::Goal();
    goal_msg.pose.header.frame_id = "map";
    goal_msg.pose.header.stamp = this->now();
    goal_msg.pose.pose.position.x = x;
    goal_msg.pose.pose.position.y = y;
    goal_msg.pose.pose.orientation.w = 1.0;

    RCLCPP_INFO(
      this->get_logger(), "Sending waypoint %zu/%zu: (%.2f, %.2f)",
      current_index_ + 1, waypoints_.size(), x, y);

    auto options = rclcpp_action::Client<NavigateToPose>::SendGoalOptions();

    options.goal_response_callback = [this](GoalHandleNav::SharedPtr handle) {
      if (!handle && !returning_home_) {  // NEW
        handle_failure();
      }
    };

    options.feedback_callback = [this](
      GoalHandleNav::SharedPtr,
      const std::shared_ptr<const NavigateToPose::Feedback> feedback)
    {
      RCLCPP_INFO_THROTTLE(
        this->get_logger(), *this->get_clock(), 1000,
        "Distance remaining: %.2f m", feedback->distance_remaining);
    };

    options.result_callback = [this](const GoalHandleNav::WrappedResult & result) {
      if (returning_home_) {
        return;
      }
      if (result.code == rclcpp_action::ResultCode::SUCCEEDED) {
        RCLCPP_INFO(
          this->get_logger(), "Reached waypoint %zu!", current_index_ + 1);
        tries_ = 0;  // NEW
        do_work();
      } else {
        RCLCPP_WARN(
          this->get_logger(), "Waypoint %zu failed or was canceled.", current_index_ + 1);
        handle_failure();  // NEW
      }
    };

    client_->async_send_goal(goal_msg, options);
  }

  void do_work()
  {
    RCLCPP_INFO(
      this->get_logger(),
      current_index_ == 0 ? "Loading package..." : "Delivering package...");

    work_timer_ = this->create_wall_timer(
      std::chrono::seconds(5),
      [this]() {
        work_timer_->cancel();
        RCLCPP_INFO(this->get_logger(), current_index_ == 0 ? "Loaded!" : "Delivered!");

        current_index_++;
        if (current_index_ < waypoints_.size()) {
          send_goal();
        } else {
          RCLCPP_INFO(this->get_logger(), "Mission complete!");
        }
      });
  }

  void handle_failure()  // NEW: give up after 3 tries
  {
    tries_++;
    if (tries_ < 3) {
      timer_->reset();
      return;
    }
    RCLCPP_ERROR(this->get_logger(), "I cannot reach this place. Going home.");
    failed_ = true;
    returning_home_ = true;
    home_timer_ = this->create_wall_timer(
      std::chrono::milliseconds(500),
      [this]() {
        home_timer_->cancel();
        send_home_goal();
      });
  }

private:
  rclcpp_action::Client<NavigateToPose>::SharedPtr client_;
  rclcpp::Subscription<std_msgs::msg::Float32>::SharedPtr battery_sub_;
  rclcpp::TimerBase::SharedPtr timer_;
  rclcpp::TimerBase::SharedPtr home_timer_;
  rclcpp::TimerBase::SharedPtr work_timer_;
  std::vector<std::pair<double, double>> waypoints_;
  size_t current_index_ = 0;
  bool returning_home_ = false;
  bool docked_ = false;
  int tries_ = 0;        // NEW
  bool failed_ = false;  // NEW
};

int main(int argc, char ** argv)
{
  rclcpp::init(argc, argv);
  rclcpp::spin(std::make_shared<MissionManagerNode>());
  rclcpp::shutdown();
  return 0;
}
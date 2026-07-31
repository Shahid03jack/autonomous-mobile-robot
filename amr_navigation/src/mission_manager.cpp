#include "amr_navigation/mission_manager.hpp"

using namespace std::chrono_literals;

namespace amr_navigation
{

MissionManager::MissionManager(const rclcpp::NodeOptions & options)
: Node("mission_manager", options),
  current_idx_(0),
  retry_count_(0),
  loop_mission_(true),
  waypoint_pause_sec_(2.0),
  max_retries_(3),
  mission_active_(false),
  goal_in_flight_(false)
{
  this->declare_parameter<bool>  ("loop_mission",        true);
  this->declare_parameter<double>("waypoint_pause_sec",  2.0);
  this->declare_parameter<int>   ("max_retries",         3);
  this->declare_parameter<int>   ("waypoint_count",      0);

  loop_mission_       = this->get_parameter("loop_mission").as_bool();
  waypoint_pause_sec_ = this->get_parameter("waypoint_pause_sec").as_double();
  max_retries_        = this->get_parameter("max_retries").as_int();

  RCLCPP_INFO(this->get_logger(), "MissionManager starting up...");
  RCLCPP_INFO(this->get_logger(),
    "Settings → loop: %s | pause: %.1fs | max_retries: %d",
    loop_mission_ ? "YES" : "NO",
    waypoint_pause_sec_,
    max_retries_);

  if (!load_waypoints()) {
    RCLCPP_FATAL(this->get_logger(),
      "No waypoints loaded. Check config/waypoints.yaml is installed "
      "and passed to this node via launch file.");
    rclcpp::shutdown();
    return;
  }

  action_client_ = rclcpp_action::create_client<NavigateToPose>(
    this, "navigate_to_pose");

  startup_timer_ = this->create_wall_timer(1s,
    [this]() {
      startup_timer_->cancel();
      wait_for_nav2_and_start();
    });
}

bool MissionManager::load_waypoints()
{
  int count = this->get_parameter("waypoint_count").as_int();

  if (count <= 0) {
    RCLCPP_ERROR(this->get_logger(),
      "waypoint_count is %d. Must be >= 1.", count);
    return false;
  }

  for (int i = 0; i < count; ++i) {
    std::string prefix = "waypoint_" + std::to_string(i);

    // Declare each sub-parameter
    this->declare_parameter<std::string>(prefix + ".name", "waypoint_" + std::to_string(i));
    this->declare_parameter<double>     (prefix + ".x",    0.0);
    this->declare_parameter<double>     (prefix + ".y",    0.0);
    this->declare_parameter<double>     (prefix + ".yaw",  0.0);

    Waypoint wp;
    wp.name = this->get_parameter(prefix + ".name").as_string();
    wp.x    = this->get_parameter(prefix + ".x").as_double();
    wp.y    = this->get_parameter(prefix + ".y").as_double();
    wp.yaw  = this->get_parameter(prefix + ".yaw").as_double();

    waypoints_.push_back(wp);

    RCLCPP_INFO(this->get_logger(),
      "  Waypoint %d: %-20s x=%.2f  y=%.2f  yaw=%.2f",
      i, wp.name.c_str(), wp.x, wp.y, wp.yaw);
  }

  RCLCPP_INFO(this->get_logger(),
    "Loaded %zu waypoints successfully.", waypoints_.size());
  return true;
}

void MissionManager::wait_for_nav2_and_start()
{
  RCLCPP_INFO(this->get_logger(),
    "Waiting for Nav2 /navigate_to_pose action server...");

  if (!action_client_->wait_for_action_server(30s)) {
    RCLCPP_FATAL(this->get_logger(),
      "Nav2 action server not available after 30s. "
      "Is navigation.launch.py running?");
    rclcpp::shutdown();
    return;
  }

  RCLCPP_INFO(this->get_logger(),
    "Nav2 ready. Starting mission!");
  RCLCPP_INFO(this->get_logger(),
    "═══════════════════════════════════════════");

  mission_active_  = true;
  current_idx_     = 0;
  retry_count_     = 0;

  send_goal(waypoints_[current_idx_]);
}

geometry_msgs::msg::PoseStamped
MissionManager::make_pose(const Waypoint & wp) const
{
  geometry_msgs::msg::PoseStamped pose;
  pose.header.frame_id = "map";
  pose.header.stamp    = this->now();

  pose.pose.position.x = wp.x;
  pose.pose.position.y = wp.y;
  pose.pose.position.z = 0.0;

  // Convert yaw angle to quaternion
  tf2::Quaternion q;
  q.setRPY(0.0, 0.0, wp.yaw);
  pose.pose.orientation = tf2::toMsg(q);

  return pose;
}

void MissionManager::send_goal(const Waypoint & wp)
{
  if (!mission_active_) return;

  RCLCPP_INFO(this->get_logger(),
    "Navigating to: %s  (x=%.2f  y=%.2f  yaw=%.2f)",
    wp.name.c_str(), wp.x, wp.y, wp.yaw);

  auto goal_msg        = NavigateToPose::Goal();
  goal_msg.pose        = make_pose(wp);

  auto send_options =
    rclcpp_action::Client<NavigateToPose>::SendGoalOptions();

  send_options.goal_response_callback =
    [this](const GoalHandle::SharedPtr & handle) {
      on_goal_response(handle);
    };

  send_options.feedback_callback =
    [this](GoalHandle::SharedPtr handle,
           const std::shared_ptr<const NavigateToPose::Feedback> fb) {
      on_feedback(handle, fb);
    };

  send_options.result_callback =
    [this](const GoalHandle::WrappedResult & result) {
      on_result(result);
    };

  goal_in_flight_ = true;
  action_client_->async_send_goal(goal_msg, send_options);
}

void MissionManager::on_goal_response(
  const GoalHandle::SharedPtr & goal_handle)
{
  if (!goal_handle) {
    RCLCPP_ERROR(this->get_logger(),
      "Goal REJECTED by Nav2. Retrying...");
    goal_in_flight_ = false;
    handle_failure();
  } else {
    RCLCPP_INFO(this->get_logger(), "Goal ACCEPTED by Nav2.");
  }
}

void MissionManager::on_feedback(
  GoalHandle::SharedPtr ,
  const std::shared_ptr<const NavigateToPose::Feedback> feedback)
{
  RCLCPP_INFO_THROTTLE(
    this->get_logger(),
    *this->get_clock(),
    2000,  
    "[%s] Distance remaining: %.2f m",
    waypoints_[current_idx_].name.c_str(),
    feedback->distance_remaining);
}

void MissionManager::on_result(const GoalHandle::WrappedResult & result)
{
  goal_in_flight_ = false;

  switch (result.code) {
    case rclcpp_action::ResultCode::SUCCEEDED:
      RCLCPP_INFO(this->get_logger(),
        "✓ Reached: %s",
        waypoints_[current_idx_].name.c_str());
      retry_count_ = 0;

      RCLCPP_INFO(this->get_logger(),
        "Pausing %.1fs at %s...",
        waypoint_pause_sec_,
        waypoints_[current_idx_].name.c_str());

      pause_timer_ = this->create_wall_timer(
        std::chrono::duration<double>(waypoint_pause_sec_),
        [this]() {
          pause_timer_->cancel();
          advance_to_next_waypoint();
        });
      break;

    case rclcpp_action::ResultCode::ABORTED:
      RCLCPP_ERROR(this->get_logger(),
        "✗ Goal ABORTED for: %s",
        waypoints_[current_idx_].name.c_str());
      handle_failure();
      break;

    case rclcpp_action::ResultCode::CANCELED:
      RCLCPP_WARN(this->get_logger(),
        "✗ Goal CANCELLED for: %s",
        waypoints_[current_idx_].name.c_str());
      handle_failure();
      break;

    default:
      RCLCPP_ERROR(this->get_logger(),
        "✗ Unknown result for: %s",
        waypoints_[current_idx_].name.c_str());
      handle_failure();
      break;
  }
}

void MissionManager::advance_to_next_waypoint()
{
  current_idx_++;

  if (current_idx_ >= waypoints_.size()) {
    RCLCPP_INFO(this->get_logger(),
      "═══════════════════════════════════════════");
    RCLCPP_INFO(this->get_logger(),
      "Mission loop complete! All waypoints visited.");

    if (loop_mission_) {
      RCLCPP_INFO(this->get_logger(),
        "Restarting from waypoint 0...");
      RCLCPP_INFO(this->get_logger(),
        "═══════════════════════════════════════════");
      current_idx_ = 0;
      retry_count_ = 0;
      send_goal(waypoints_[current_idx_]);
    } else {
      RCLCPP_INFO(this->get_logger(),
        "loop_mission=false. Mission complete. Shutting down.");
      mission_active_ = false;
      rclcpp::shutdown();
    }
  } else {
    send_goal(waypoints_[current_idx_]);
  }
}

void MissionManager::handle_failure()
{
  retry_count_++;
  const auto & wp = waypoints_[current_idx_];

  if (retry_count_ <= max_retries_) {
    RCLCPP_WARN(this->get_logger(),
      "Retrying %s (attempt %d / %d) in 3 seconds...",
      wp.name.c_str(), retry_count_, max_retries_);

    pause_timer_ = this->create_wall_timer(3s,
      [this]() {
        pause_timer_->cancel();
        send_goal(waypoints_[current_idx_]);
      });
  } else {
    RCLCPP_ERROR(this->get_logger(),
      "Failed to reach %s after %d attempts. Skipping.",
      wp.name.c_str(), max_retries_);
    retry_count_ = 0;
    advance_to_next_waypoint();
  }
}

}  

int main(int argc, char ** argv)
{
  rclcpp::init(argc, argv);

  // MultiThreadedExecutor so action callbacks and timers
  // don't block each other
  rclcpp::executors::MultiThreadedExecutor executor;
  auto node = std::make_shared<amr_navigation::MissionManager>();
  executor.add_node(node);
  executor.spin();

  rclcpp::shutdown();
  return 0;
}
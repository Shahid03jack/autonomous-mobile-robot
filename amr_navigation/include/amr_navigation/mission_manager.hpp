#ifndef AMR_NAVIGATION__MISSION_MANAGER_HPP_
#define AMR_NAVIGATION__MISSION_MANAGER_HPP_

#include <string>
#include <vector>
#include <memory>
#include <functional>
#include <chrono>

#include "rclcpp/rclcpp.hpp"
#include "rclcpp_action/rclcpp_action.hpp"
#include "geometry_msgs/msg/pose_stamped.hpp"
#include "nav2_msgs/action/navigate_to_pose.hpp"
#include "tf2/LinearMath/Quaternion.h"
#include "tf2_geometry_msgs/tf2_geometry_msgs.hpp"

namespace amr_navigation
{

struct Waypoint
{
  std::string name;   
  double      x;      
  double      y;      
  double      yaw;    
};

class MissionManager : public rclcpp::Node
{
public:
  
  using NavigateToPose = nav2_msgs::action::NavigateToPose;
  using GoalHandle     = rclcpp_action::ClientGoalHandle<NavigateToPose>;

  
  explicit MissionManager(const rclcpp::NodeOptions & options =
    rclcpp::NodeOptions());

  ~MissionManager() = default;

private:
  
  rclcpp_action::Client<NavigateToPose>::SharedPtr action_client_;

  rclcpp::TimerBase::SharedPtr startup_timer_;   
  rclcpp::TimerBase::SharedPtr pause_timer_;    

  
  std::vector<Waypoint> waypoints_;
  std::size_t           current_idx_;   
  int                   retry_count_;    
  
  bool   loop_mission_;        
  double waypoint_pause_sec_;  
  int    max_retries_;         

  bool mission_active_;
  bool goal_in_flight_;

  bool load_waypoints();

  void wait_for_nav2_and_start();

  geometry_msgs::msg::PoseStamped make_pose(const Waypoint & wp) const;

  void send_goal(const Waypoint & wp);

  void on_goal_response(const GoalHandle::SharedPtr & goal_handle);

  void on_feedback(
    GoalHandle::SharedPtr goal_handle,
    const std::shared_ptr<const NavigateToPose::Feedback> feedback);

  void on_result(const GoalHandle::WrappedResult & result);

  void advance_to_next_waypoint();

  void handle_failure();

};  
}  

#endif  
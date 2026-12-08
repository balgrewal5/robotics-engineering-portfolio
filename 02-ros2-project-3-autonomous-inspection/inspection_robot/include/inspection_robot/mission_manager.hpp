#ifndef INSPECTION_ROBOT_MISSION_MANAGER_HPP
#define INSPECTION_ROBOT_MISSION_MANAGER_HPP

#include <memory>
#include <string>
#include <vector>
#include <chrono>
#include <cstddef>

#include "rclcpp/rclcpp.hpp"
#include "rclcpp_action/rclcpp_action.hpp"
#include "std_msgs/msg/string.hpp"
#include "std_srvs/srv/trigger.hpp"
#include "sensor_msgs/msg/laser_scan.hpp"
#include "nav_msgs/msg/odometry.hpp"
#include "nav2_msgs/action/navigate_to_pose.hpp"
#include "geometry_msgs/msg/pose_with_covariance_stamped.hpp"

enum class State
{
    IDLE,
    NAVIGATING,
    INSPECTING,
    COMPLETE,
    FAULT
};

struct Waypoint
{
    double x;
    double y;
    double yaw;
};

class MissionManager : public rclcpp::Node
{
public:
    MissionManager();

private:
    using NavigateToPose = nav2_msgs::action::NavigateToPose;
    using GoalHandle = rclcpp_action::ClientGoalHandle<NavigateToPose>;
    using Clock = std::chrono::steady_clock;

    State current_state_ = State::IDLE;

    std::vector<Waypoint> waypoints_;
    std::size_t current_waypoint_ = 0;

    double inspection_duration_;
    double sensor_timeout_;
    double navigation_timeout_;
    double odom_timeout_;

    std::string log_file_;

    bool pose_received_ = false;
    bool scan_received_ = false;
    bool odom_received_ = false;
    bool robot_stationary_ = false;
    bool goal_pending_ = false;

    double robot_x_ = 0.0;
    double robot_y_ = 0.0;

    Clock::time_point last_scan_;
    Clock::time_point last_odom_;
    Clock::time_point navigation_started_;
    Clock::time_point stationary_since_;

    void set_state(State new_state);
    std::string state_to_string(State state);
    void load_waypoints();
    void publish_status();

    void send_navigation_goal();
    void begin_inspection();
    void finish_inspection();
    bool log_inspection();

    void watchdog_callback();
    void enter_fault(const std::string & reason);
    void cancel_navigation();

    bool sensors_healthy();
    bool robot_stopped();

    void start_mission(
        std_srvs::srv::Trigger::Request::SharedPtr request,
        std_srvs::srv::Trigger::Response::SharedPtr response);

    void reset_fault(
        std_srvs::srv::Trigger::Request::SharedPtr request,
        std_srvs::srv::Trigger::Response::SharedPtr response);

    rclcpp::Service<std_srvs::srv::Trigger>::SharedPtr start_service_;
    rclcpp::Service<std_srvs::srv::Trigger>::SharedPtr reset_service_;

    rclcpp::Publisher<std_msgs::msg::String>::SharedPtr status_publisher_;

    rclcpp::Subscription<
        geometry_msgs::msg::PoseWithCovarianceStamped
    >::SharedPtr pose_subscription_;

    rclcpp::Subscription<sensor_msgs::msg::LaserScan>::SharedPtr
        scan_subscription_;

    rclcpp::Subscription<nav_msgs::msg::Odometry>::SharedPtr
        odom_subscription_;

    rclcpp_action::Client<NavigateToPose>::SharedPtr nav_client_;

    GoalHandle::SharedPtr active_goal_;

    rclcpp::TimerBase::SharedPtr status_timer_;
    rclcpp::TimerBase::SharedPtr inspection_timer_;
    rclcpp::TimerBase::SharedPtr watchdog_timer_;
};

#endif

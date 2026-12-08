
#include "inspection_robot/mission_manager.hpp"
#include "inspection_robot/mission_logic.hpp"

#include <cmath>
#include <fstream>
#include <iomanip>
#include <stdexcept>

MissionManager::MissionManager() : Node("mission_manager")
{
    status_publisher_ =
        this->create_publisher<std_msgs::msg::String>(
            "mission_status", 10);

    nav_client_ =
        rclcpp_action::create_client<NavigateToPose>(
            this, "navigate_to_pose");

    inspection_duration_ =
        this->declare_parameter<double>("inspection_duration", 2.0);

    sensor_timeout_ =
        this->declare_parameter<double>("sensor_timeout", 2.0);

    navigation_timeout_ =
        this->declare_parameter<double>("navigation_timeout", 180.0);

    odom_timeout_ =
        this->declare_parameter<double>("odom_timeout", 2.0);

    log_file_ =
        this->declare_parameter<std::string>(
            "log_file", "inspection_log.csv");

    for (double value : {
        inspection_duration_, sensor_timeout_,
        navigation_timeout_, odom_timeout_})
    {
        if (!std::isfinite(value) || value < 0.1)
        {
            throw std::runtime_error("Invalid timeout parameter");
        }
    }

    // LOCALISATION SUBSCRIBER

    pose_subscription_ =
        this->create_subscription<
            geometry_msgs::msg::PoseWithCovarianceStamped>(
            "amcl_pose",
            rclcpp::QoS(1).reliable().transient_local(),
            [this](
                geometry_msgs::msg::PoseWithCovarianceStamped::SharedPtr msg)
            {
                robot_x_ = msg->pose.pose.position.x;
                robot_y_ = msg->pose.pose.position.y;

                pose_received_ =
                    std::isfinite(robot_x_) &&
                    std::isfinite(robot_y_);
            });

    // LIDAR SUBSCRIBER

    scan_subscription_ =
        this->create_subscription<sensor_msgs::msg::LaserScan>(
            "scan",
            rclcpp::SensorDataQoS(),
            [this](sensor_msgs::msg::LaserScan::SharedPtr msg)
            {
                if (!msg->ranges.empty())
                {
                    last_scan_ = Clock::now();
                    scan_received_ = true;
                }
            });

    // ODOMETRY SUBSCRIBER

    odom_subscription_ =
        this->create_subscription<nav_msgs::msg::Odometry>(
            "odom",
            rclcpp::SensorDataQoS(),
            [this](nav_msgs::msg::Odometry::SharedPtr msg)
            {
                auto now = Clock::now();

                bool continuous =
                    odom_received_ &&
                    std::chrono::duration<double>(
                        now - last_odom_).count() < odom_timeout_;

                double linear = std::hypot(
                    msg->twist.twist.linear.x,
                    msg->twist.twist.linear.y);

                double angular =
                    std::abs(msg->twist.twist.angular.z);

                bool stopped =
                    linear < 0.02 && angular < 0.05;

                if (stopped && (!robot_stationary_ || !continuous))
                {
                    stationary_since_ = now;
                }

                robot_stationary_ = stopped;
                odom_received_ = true;
                last_odom_ = now;
            });

    // SERVICES

    start_service_ =
        this->create_service<std_srvs::srv::Trigger>(
            "start_mission",
            [this](
                std_srvs::srv::Trigger::Request::SharedPtr request,
                std_srvs::srv::Trigger::Response::SharedPtr response)
            {
                start_mission(request, response);
            });

    reset_service_ =
        this->create_service<std_srvs::srv::Trigger>(
            "reset_fault",
            [this](
                std_srvs::srv::Trigger::Request::SharedPtr request,
                std_srvs::srv::Trigger::Response::SharedPtr response)
            {
                reset_fault(request, response);
            });

    load_waypoints();

    status_timer_ = this->create_wall_timer(
        std::chrono::seconds(1),
        [this]() { publish_status(); });

    watchdog_timer_ = this->create_wall_timer(
        std::chrono::milliseconds(100),
        [this]() { watchdog_callback(); });

    RCLCPP_INFO(
        this->get_logger(),
        "Mission manager with fault monitoring ready");
}


// STATE MACHINE

std::string MissionManager::state_to_string(State state)
{
    switch (state)
    {
        case State::IDLE: return "IDLE";
        case State::NAVIGATING: return "NAVIGATING";
        case State::INSPECTING: return "INSPECTING";
        case State::COMPLETE: return "COMPLETE";
        case State::FAULT: return "FAULT";
        default: return "UNKNOWN";
    }
}

void MissionManager::set_state(State new_state)
{
    RCLCPP_INFO(
        this->get_logger(),
        "State transition: %s -> %s",
        state_to_string(current_state_).c_str(),
        state_to_string(new_state).c_str());

    current_state_ = new_state;
    publish_status();
}


// PARAMETERS

void MissionManager::load_waypoints()
{
    auto values =
        this->declare_parameter<std::vector<double>>(
            "waypoints",
            {
                1.48, -0.07, 0.0,
                2.57, -0.02, 0.0,
                1.91, -1.35, 0.0
            });

    if (values.empty() || values.size() % 3 != 0)
    {
        throw std::runtime_error("Invalid waypoint configuration");
    }

    for (std::size_t i = 0; i < values.size(); i += 3)
    {
        if (!std::isfinite(values[i]) ||
            !std::isfinite(values[i + 1]) ||
            !std::isfinite(values[i + 2]))
        {
            throw std::runtime_error("Invalid waypoint values");
        }

        waypoints_.push_back(
            {values[i], values[i + 1], values[i + 2]});
    }

    RCLCPP_INFO(
        this->get_logger(),
        "Loaded %zu waypoints",
        waypoints_.size());
}


// STATUS PUBLISHER

void MissionManager::publish_status()
{
    std_msgs::msg::String msg;
    msg.data = state_to_string(current_state_);
    status_publisher_->publish(msg);
}


// HEALTH CHECKS

bool MissionManager::sensors_healthy()
{
    auto now = Clock::now();

    return scan_received_ &&
           odom_received_ &&
           pose_received_ &&
           this->count_publishers("amcl_pose") > 0 &&
           std::chrono::duration<double>(
               now - last_scan_).count() < sensor_timeout_ &&
           std::chrono::duration<double>(
               now - last_odom_).count() < odom_timeout_;
}

bool MissionManager::robot_stopped()
{
    auto now = Clock::now();

    return odom_received_ &&
           robot_stationary_ &&
           std::chrono::duration<double>(
               now - last_odom_).count() < odom_timeout_ &&
           std::chrono::duration<double>(
               now - stationary_since_).count() >= 0.5;
}


// WATCHDOG

void MissionManager::watchdog_callback()
{
    if (current_state_ != State::NAVIGATING &&
        current_state_ != State::INSPECTING)
    {
        return;
    }

    auto now = Clock::now();

    if (!scan_received_ ||
        mission_logic::timed_out(std::chrono::duration<double>(
            now - last_scan_).count(), sensor_timeout_))
    {
        enter_fault("LiDAR watchdog timeout");
        return;
    }

    if (!sensors_healthy())
    {
        enter_fault("Odometry or localisation unavailable");
        return;
    }

    if (!nav_client_->action_server_is_ready())
    {
        enter_fault("Nav2 action server unavailable");
        return;
    }

    if (current_state_ == State::NAVIGATING &&
        mission_logic::timed_out(std::chrono::duration<double>(
            now - navigation_started_).count(), navigation_timeout_))
    {
        enter_fault("Navigation timeout");
    }
}


// FAULT HANDLING

void MissionManager::enter_fault(const std::string & reason)
{
    if (current_state_ == State::FAULT)
    {
        return;
    }

    RCLCPP_ERROR(
        this->get_logger(),
        "FAULT DETECTED: %s",
        reason.c_str());

    set_state(State::FAULT);

    if (inspection_timer_)
    {
        inspection_timer_->cancel();
    }

    cancel_navigation();
}

void MissionManager::cancel_navigation()
{
    if (active_goal_)
    {
        try
        {
            nav_client_->async_cancel_goal(active_goal_);

            RCLCPP_WARN(
                this->get_logger(),
                "Navigation cancellation requested");
        }
        catch (const std::exception & error)
        {
            RCLCPP_ERROR(
                this->get_logger(),
                "Cancellation failed: %s",
                error.what());
        }
    }
}


// START MISSION

void MissionManager::start_mission(
    std_srvs::srv::Trigger::Request::SharedPtr request,
    std_srvs::srv::Trigger::Response::SharedPtr response)
{
    (void)request;

    if (current_state_ != State::IDLE)
    {
        response->success = false;
        response->message = "Robot is not idle";
        return;
    }

    if (!nav_client_->action_server_is_ready())
    {
        response->success = false;
        response->message = "Nav2 unavailable";
        return;
    }

    if (!sensors_healthy() || !robot_stopped())
    {
        response->success = false;
        response->message = "Health or stationary check failed";
        return;
    }

    current_waypoint_ = 0;
    send_navigation_goal();

    response->success = current_state_ == State::NAVIGATING;

    response->message = response->success ?
        "Mission started" : "Mission start failed";
}


// NAVIGATION ACTION CLIENT

void MissionManager::send_navigation_goal()
{
    if (current_waypoint_ >= waypoints_.size())
    {
        set_state(State::COMPLETE);

        RCLCPP_INFO(
            this->get_logger(),
            "All inspection waypoints completed");

        return;
    }

    if (!nav_client_->action_server_is_ready())
    {
        enter_fault("Nav2 unavailable");
        return;
    }

    const auto & waypoint = waypoints_[current_waypoint_];

    NavigateToPose::Goal goal;

    goal.pose.header.frame_id = "map";
    goal.pose.header.stamp = this->now();

    goal.pose.pose.position.x = waypoint.x;
    goal.pose.pose.position.y = waypoint.y;

    goal.pose.pose.orientation.z = std::sin(waypoint.yaw / 2.0);
    goal.pose.pose.orientation.w = std::cos(waypoint.yaw / 2.0);

    navigation_started_ = Clock::now();

    set_state(State::NAVIGATING);

    RCLCPP_INFO(
        this->get_logger(),
        "Navigating to waypoint %zu: (%.2f, %.2f)",
        current_waypoint_ + 1,
        waypoint.x,
        waypoint.y);

    auto options =
        rclcpp_action::Client<NavigateToPose>::SendGoalOptions();

    options.goal_response_callback =
        [this](GoalHandle::SharedPtr goal_handle)
        {
            goal_pending_ = false;

            if (!goal_handle)
            {
                enter_fault("Navigation goal rejected");
                return;
            }

            active_goal_ = goal_handle;

            if (current_state_ == State::FAULT)
            {
                cancel_navigation();
                return;
            }

            RCLCPP_INFO(
                this->get_logger(),
                "Navigation goal accepted");
        };

    options.result_callback =
        [this](const GoalHandle::WrappedResult & result)
        {
            active_goal_.reset();
            goal_pending_ = false;

            if (current_state_ == State::FAULT)
            {
                RCLCPP_INFO(
                    this->get_logger(),
                    "Navigation action terminated during fault");
                return;
            }

            if (current_state_ != State::NAVIGATING)
            {
                return;
            }

            if (result.code == rclcpp_action::ResultCode::SUCCEEDED)
            {
                begin_inspection();
            }
            else
            {
                enter_fault("Navigation failed");
            }
        };

    try
    {
        goal_pending_ = true;
        nav_client_->async_send_goal(goal, options);
    }
    catch (const std::exception & error)
    {
        goal_pending_ = false;
        enter_fault(error.what());
    }
}


// INSPECTION

void MissionManager::begin_inspection()
{
    set_state(State::INSPECTING);

    RCLCPP_INFO(
        this->get_logger(),
        "Inspecting waypoint %zu",
        current_waypoint_ + 1);

    auto duration =
        std::chrono::duration_cast<std::chrono::milliseconds>(
            std::chrono::duration<double>(inspection_duration_));

    inspection_timer_ = this->create_wall_timer(
        duration,
        [this]()
        {
            inspection_timer_->cancel();
            finish_inspection();
        });
}

void MissionManager::finish_inspection()
{
    if (current_state_ != State::INSPECTING)
    {
        return;
    }

    if (!sensors_healthy())
    {
        enter_fault("Sensor health check failed during inspection");
        return;
    }

    if (!log_inspection())
    {
        enter_fault("Inspection logging failed");
        return;
    }

    RCLCPP_INFO(
        this->get_logger(),
        "Inspection %zu completed",
        current_waypoint_ + 1);

    current_waypoint_++;
    send_navigation_goal();
}


// CSV LOGGING

bool MissionManager::log_inspection()
{
    if (!pose_received_)
    {
        return false;
    }

    std::ofstream file(log_file_, std::ios::app);

    if (!file.is_open())
    {
        return false;
    }

    if (file.tellp() == std::streampos(0))
    {
        file << "ros_time_s,waypoint,target_x,target_y,"
             << "robot_x,robot_y,inspection,status\n";
    }

    const auto & waypoint = waypoints_[current_waypoint_];

    file << std::fixed << std::setprecision(3)
         << this->now().seconds() << ","
         << current_waypoint_ + 1 << ","
         << waypoint.x << ","
         << waypoint.y << ","
         << robot_x_ << ","
         << robot_y_ << ","
         << "SIMULATED,COMPLETE\n";

    file.flush();

    return file.good();
}


// CONTROLLED FAULT RESET

void MissionManager::reset_fault(
    std_srvs::srv::Trigger::Request::SharedPtr request,
    std_srvs::srv::Trigger::Response::SharedPtr response)
{
    (void)request;

    if (current_state_ != State::FAULT)
    {
        response->success = false;
        response->message = "Robot is not in FAULT state";
        return;
    }

    if (!mission_logic::navigation_terminated(
        static_cast<bool>(active_goal_), goal_pending_))
    {
        response->success = false;
        response->message = "Navigation not yet terminated";
        return;
    }

    if (!mission_logic::reset_allowed(
        sensors_healthy(), robot_stopped(),
        nav_client_->action_server_is_ready()))
    {
        response->success = false;
        response->message = "System health check failed";
        return;
    }

    current_waypoint_ = 0;

    set_state(State::IDLE);

    response->success = true;
    response->message = "Fault reset. Ready for new mission";
}

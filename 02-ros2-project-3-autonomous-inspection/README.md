
# Autonomous Inspection Robot — C++ ROS 2 Mission Management & Fault Handling
[![Inspection Robot CI](https://github.com/balgrewal5/robotics-engineering-portfolio/actions/workflows/inspection_ci.yml/badge.svg)](https://github.com/balgrewal5/robotics-engineering-portfolio/actions/workflows/inspection_ci.yml)

![Autonomous Navigation](media/autonomous_navigation.png)

*Autonomous mobile robot using Nav2, AMCL localisation and a custom C++ mission manager.*

## Overview

An autonomous inspection robot developed using ROS 2 Jazzy and C++17, capable of executing predefined waypoint missions, recording inspection data and responding to sensor and navigation failures through a finite state machine.

The project focuses on robotics software architecture, autonomous decision-making, reliability and automated testing.

## Key Features

- Custom C++ mission manager
- Finite State Machine (FSM)
- Autonomous waypoint sequencing
- Asynchronous Nav2 action client
- Configurable mission parameters
- Mission start and fault reset services
- LiDAR watchdog monitoring
- Navigation timeout detection
- Active goal cancellation
- Odometry-based stationary checks
- Controlled fault recovery
- CSV inspection data logging
- 11 automated GoogleTest unit tests
- Docker build and test configuration

## Technology Stack

| Technology | Application |
|---|---|
| ROS 2 Jazzy | Robotics middleware |
| C++17 | Mission management |
| Python | Launch configuration |
| Gazebo Harmonic | Simulation |
| TurtleBot3 Burger | Mobile robot platform |
| Nav2 | Autonomous navigation |
| AMCL | Localisation |
| GoogleTest | Unit testing |
| Docker | Reproducible build environment |
| GitHub Actions | Continuous integration (planned) |

## System Architecture

```mermaid
flowchart TD
    A[Mission Start Service] --> B[C++ Mission Manager]
    B <--> C[Nav2 Action Server]
    D[LiDAR] --> E[Watchdog]
    E --> B
    F[AMCL Localisation] --> B
    G[Odometry] --> B
    B --> H[Mission Status Topic]
    B --> I[CSV Inspection Log]
    J[Fault Reset Service] --> B
    C --> K[TurtleBot3]
```

## Finite State Machine

```mermaid
stateDiagram-v2
    [*] --> IDLE
    IDLE --> NAVIGATING: Start mission
    NAVIGATING --> INSPECTING: Goal reached
    INSPECTING --> NAVIGATING: Next waypoint
    INSPECTING --> COMPLETE: All waypoints completed
    NAVIGATING --> FAULT: Failure or timeout
    INSPECTING --> FAULT: Sensor failure
    FAULT --> IDLE: Controlled reset
```

## Simulation Environment

![Gazebo Environment](media/gazebo_environment.png)

The TurtleBot3 Burger operates within a mapped environment containing multiple obstacles.

The navigation infrastructure from ROS 2 Project 2 is reused, allowing this project to focus on custom software development and mission reliability.

## Autonomous Mission Execution

The robot autonomously navigates three predefined inspection waypoints without requiring individual navigation commands from an operator.

| Waypoint | X (m) | Y (m) | Yaw (rad) |
|---|---:|---:|---:|
| 1 | 1.48 | -0.07 | 0.0 |
| 2 | 2.57 | -0.02 | 0.0 |
| 3 | 1.91 | -1.35 | 0.0 |

![Mission Completion](media/mission_complete.png)

*Successful autonomous completion of all three inspection waypoints.*

## Inspection Data Logging

The mission manager records timestamps, target coordinates, estimated robot positions and simulated inspection results in a CSV file.

![Inspection Log](media/inspection_log.png)

[View CSV inspection results](results/inspection_log.csv)

## Fault Detection and Recovery

A watchdog monitors incoming LiDAR messages. When sensor communication is interrupted:

1. The watchdog detects the sensor timeout.
2. The mission manager transitions to FAULT.
3. Active navigation cancellation is requested.
4. Mission execution remains suspended.
5. Fault reset is rejected while health checks fail.
6. A controlled reset returns the robot to IDLE.

![Fault Detection](media/fault_detection.png)

*Experimental LiDAR communication failure, watchdog detection and navigation termination.*

## Results and Testing

| Test | Result |
|---|---|
| Autonomous three-waypoint mission | Passed |
| FSM state transitions | Passed |
| Inspection data logging | Passed |
| Navigation failure detection | Passed |
| LiDAR watchdog detection | Passed |
| Navigation cancellation | Passed |
| Fault reset rejection during failure | Passed |
| Controlled fault recovery | Passed |
| GoogleTest unit tests | 11/11 passed |
| Final local build and regression testing | Passed |

Autonomous mission execution and fault recovery were demonstrated in simulation during development. Final regression testing verified compilation and unit-test results.

## Engineering Challenges

### Nav2 Communication Timeouts

Internal action acknowledgement timeouts initially prevented successful navigation. Increasing the timeout and restoring the customised Nav2 configuration enabled successful mission execution.

### DDS Communication Instability

Fast DDS shared-memory transport errors interrupted communication between Gazebo and ROS 2. A clean WSL restart and consistent UDP transport configuration restored communication.

### Controlled Fault Recovery

Sensor-health checks, navigation termination checks and odometry-based stationary checks were implemented to prevent premature mission restart following a detected failure.

## Building and Testing

Copy the inspection_robot package into a ROS 2 Jazzy workspace's src directory.

```bash
source /opt/ros/jazzy/setup.bash
rosdep install --from-paths src --ignore-src -r -y
colcon build --packages-select inspection_robot
source install/setup.bash
colcon test --packages-select inspection_robot
colcon test-result --verbose
```

## Running the Mission Manager

With Gazebo, AMCL and Nav2 running and the robot localised:

```bash
ros2 launch inspection_robot inspection.launch.py
```

Start the mission:

```bash
ros2 service call /start_mission std_srvs/srv/Trigger "{}"
```

Monitor mission status:

```bash
ros2 topic echo /mission_status
```

Request fault reset:

```bash
ros2 service call /reset_fault std_srvs/srv/Trigger "{}"
```

## Docker

From the inspection_robot package directory:

```bash
docker build -t inspection_robot .
docker run --rm inspection_robot
```

The Docker environment is designed to compile the mission manager and execute its automated tests without requiring graphical simulation.

## Future Improvements

- Physical robot deployment
- Camera-based inspection and defect detection
- Improved localisation accuracy and freshness checks
- Quantitative navigation accuracy benchmarking
- Expanded integration and regression testing
- Hardware-level safety mechanisms

The current inspection process is simulated. Fault-handling functionality is not a safety-rated emergency stop system.

## Source Code

- [ROS 2 Package](inspection_robot/)
- [C++ Mission Manager](inspection_robot/src/mission_manager.cpp)
- [Automated Unit Tests](inspection_robot/test/test_mission.cpp)
- [Dockerfile](inspection_robot/Dockerfile)
- [Navigation Configuration](navigation/)
- [Experimental Results](results/)

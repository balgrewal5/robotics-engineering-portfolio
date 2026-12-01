# Autonomous Mobile Robot Navigation — ROS 2, SLAM & Nav2

## Overview

An autonomous navigation system integrating ROS 2 Jazzy, SLAM Toolbox, AMCL and Nav2 on a simulated TurtleBot3 Burger in Gazebo.

The robot maps its environment, estimates its position, plans collision-aware paths and autonomously navigates to user-defined destinations.

![Autonomous Navigation in RViz2](media/nav2_costmaps.png)

*Autonomous navigation with LiDAR localisation, global path planning and obstacle costmaps.*

## Key Features

- LiDAR-based SLAM and occupancy grid mapping.
- AMCL probabilistic localisation.
- TF2 coordinate frame management.
- Global path planning and local trajectory control.
- Costmap-based obstacle avoidance.
- Autonomous goal-directed navigation.
- ROS 2 lifecycle management and system integration.

## Technology Stack

| Technology | Purpose |
|---|---|
| ROS 2 Jazzy | Middleware and node communication |
| Gazebo | Robot simulation |
| TurtleBot3 Burger | Differential-drive mobile robot |
| SLAM Toolbox | Environment mapping |
| AMCL | Probabilistic localisation |
| Nav2 | Path planning and autonomous navigation |
| TF2 | Coordinate transformations |
| RViz2 | Visualisation and navigation interface |
| Ubuntu 24.04 / WSL2 | Development environment |
| Python & YAML | Launch files and system configuration |

## System Architecture

```mermaid
flowchart TD
    A[Gazebo - TurtleBot3 Burger] --> B[LiDAR /scan]
    A --> C[Odometry /odom]

    subgraph Mapping
        B --> D[SLAM Toolbox]
        C --> D
        D --> E[Saved Occupancy Map]
    end

    subgraph Localisation
        E --> F[Map Server]
        F --> G[AMCL]
        B --> G
        C --> G
        G --> H[TF2 - map to odom]
    end

    subgraph Navigation
        F --> I[Global and Local Costmaps]
        B --> I
        H --> I
        J[RViz2 Navigation Goal] --> K[Nav2 Behaviour Tree]
        K --> L[Global Planner]
        I --> L
        L --> M[Local Controller]
        I --> M
        M --> N[Collision Monitor]
    end

    N -->|Velocity Commands| A
```

## SLAM & Occupancy Grid Mapping

SLAM Toolbox was used to generate a 2D occupancy grid map using LiDAR measurements and wheel odometry.

![SLAM Occupancy Map](media/slam_occupancy_map.png)

| Map Parameter | Value |
|---|---|
| Resolution | 0.05 m/cell |
| Dimensions | 111 × 103 cells |
| Sensor | 2D LiDAR |
| Output | PGM image and YAML metadata |

The saved map provides the reference environment for AMCL localisation and autonomous navigation.

## AMCL Localisation

Adaptive Monte Carlo Localisation (AMCL) estimates the robot's position and orientation within the saved map using LiDAR, odometry and particle filtering.

![AMCL Localisation](media/amcl_localisation_lidar_alignment.png)

**Key implementation details:**
- Particle filter-based pose estimation.
- LiDAR scan alignment with the occupancy map.
- Pose initialisation using `/initialpose`.
- TF2 transformation between `map` and `odom`.

## Autonomous Navigation & Obstacle Avoidance

Nav2 integrates localisation, path planning and motion control to navigate autonomously towards user-defined destinations.

**Navigation pipeline:**
- Global planner generates a collision-aware path.
- Local controller calculates velocity commands.
- Costmaps represent obstacles and safety margins.
- Collision monitor provides an additional safety layer.
- Behaviour trees coordinate navigation tasks.

## Experimental Results

The navigation system was tested in a simulated indoor environment containing walls, corridors and pillars.

| Test | Result |
|---|---|
| Occupancy grid mapping | Pass |
| AMCL pose estimation | Pass |
| TF2 coordinate transformations | Pass |
| Global path planning | Pass |
| Autonomous goal completion | Pass |
| Obstacle avoidance | Pass |

**Repeatability:** 3/3 successful consecutive navigation trials in one test session.

![Successful Navigation](media/successful_nav2_completion.png)

*Nav2 controller confirming successful goal completion.*

Intermittent localisation and communication instability was observed during additional testing.

## Engineering Challenges & Solutions

| Challenge | Engineering Response |
|---|---|
| LiDAR sensor timeouts | Adjusted collision monitor timeout for simulation |
| Lifecycle heartbeat failures | Increased bond timeout from 4 to 10 seconds |
| Nav2 container instability | Switched to separate node processes |
| Localisation misalignment | Reinitialised AMCL and cleared costmaps |
| Missing TF transformations | Verified coordinate frames before navigation startup |
| RViz performance issues | Reduced rendering frequency |
| DDS communication errors | Implemented a controlled WSL restart and startup sequence |

These mitigations enabled successful navigation trials, although intermittent communication instability remained unresolved.

## Installation & Execution

### Requirements
- Ubuntu 24.04
- ROS 2 Jazzy
- TurtleBot3 simulation packages
- SLAM Toolbox
- Nav2

### Execution

Launch the following components in separate terminals:

1. Gazebo simulation.
2. Map Server and AMCL localisation.
3. RViz2 visualisation.
4. Initialise the robot pose and verify TF2.
5. Nav2 navigation stack.

Set a navigation goal in RViz2 to initiate autonomous navigation.

### Project Structure

```text
├── maps/       # Saved occupancy map
├── config/     # Nav2 parameters
├── launch/     # Custom launch files
├── media/      # Experimental screenshots
└── README.md
```
## Future Improvements

- Improve DDS communication and localisation stability.
- Extend testing across more complex environments.
- Validate navigation and recovery behaviours on physical hardware.

FROM ros:jazzy-ros-base

SHELL ["/bin/bash", "-c"]

WORKDIR /ros2_ws

COPY . src/inspection_robot/

RUN apt-get update && \
    rosdep update && \
    rosdep install --from-paths src \
    --ignore-src --rosdistro jazzy -y

RUN source /opt/ros/jazzy/setup.bash && \
    colcon build --packages-select inspection_robot

CMD ["bash", "-c", "source /opt/ros/jazzy/setup.bash && source install/setup.bash && colcon test --packages-select inspection_robot && colcon test-result --verbose"]

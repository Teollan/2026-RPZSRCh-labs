FROM ros:jazzy

RUN apt-get update \
    && apt-get upgrade -y \
    && apt-get install -y --no-install-recommends \
        libpcl-dev \
        ros-${ROS_DISTRO}-smacc2 \
        ros-${ROS_DISTRO}-behaviortree-cpp \
        ros-${ROS_DISTRO}-ros2-control \
        ros-${ROS_DISTRO}-ros2-controllers \
        ros-${ROS_DISTRO}-rtest \
        libgmock-dev \
        python3-matplotlib \
        ros-${ROS_DISTRO}-ros-gz \
        ros-${ROS_DISTRO}-turtlebot3-gazebo \
    && rm -rf /var/lib/apt/lists/*

RUN echo 'ubuntu ALL=(ALL) NOPASSWD:ALL' > /etc/sudoers.d/ubuntu \
    && chmod 0440 /etc/sudoers.d/ubuntu

RUN echo 'source /opt/ros/$ROS_DISTRO/setup.bash' >> /etc/bash.bashrc

ENV TURTLEBOT3_MODEL=burger

WORKDIR /RPZSRCh

COPY --chmod=755 entrypoint.sh /entrypoint.sh

USER ubuntu

ENTRYPOINT ["/entrypoint.sh"]

CMD ["bash"]

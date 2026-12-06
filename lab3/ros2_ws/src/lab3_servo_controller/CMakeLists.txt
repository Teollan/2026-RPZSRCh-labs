cmake_minimum_required(VERSION 3.20)
project(lab3_servo_controller)

if(CMAKE_COMPILER_IS_GNUCXX OR CMAKE_CXX_COMPILER_ID MATCHES "Clang")
  add_compile_options(-Wall -Wextra -Wpedantic)
endif()

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(ament_cmake REQUIRED)
find_package(rclcpp REQUIRED)
find_package(rclcpp_lifecycle REQUIRED)
find_package(std_msgs REQUIRED)
find_package(hardware_interface REQUIRED)
find_package(controller_interface REQUIRED)
find_package(pluginlib REQUIRED)

# Plugins loaded by controller_manager: the simulated hardware and both regulators.
add_library(${PROJECT_NAME} SHARED
  src/servo_actuator.cpp
  src/p_controller.cpp
  src/pd_controller.cpp
)
target_include_directories(${PROJECT_NAME} PUBLIC
  $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
  $<INSTALL_INTERFACE:include>
)
target_link_libraries(${PROJECT_NAME} PUBLIC
  rclcpp::rclcpp
  rclcpp_lifecycle::rclcpp_lifecycle
  hardware_interface::hardware_interface
  controller_interface::controller_interface
  pluginlib::pluginlib
  ${std_msgs_TARGETS}
)

pluginlib_export_plugin_description_file(hardware_interface servo_actuator_plugin.xml)
pluginlib_export_plugin_description_file(controller_interface controllers_plugin.xml)

add_executable(robot_brain src/robot_brain.cpp)
target_link_libraries(robot_brain rclcpp::rclcpp ${std_msgs_TARGETS})

# Plain C++, no ROS: the same model in simulated time for plots and sweeps.
add_executable(servo_sim src/servo_sim.cpp)
target_include_directories(servo_sim PRIVATE include)

install(TARGETS ${PROJECT_NAME}
  LIBRARY DESTINATION lib
  ARCHIVE DESTINATION lib
  RUNTIME DESTINATION bin
)
install(TARGETS robot_brain servo_sim DESTINATION lib/${PROJECT_NAME})
install(PROGRAMS scripts/plot_servo.py DESTINATION lib/${PROJECT_NAME})
install(DIRECTORY include/ DESTINATION include)
install(DIRECTORY config description launch DESTINATION share/${PROJECT_NAME})

ament_package()

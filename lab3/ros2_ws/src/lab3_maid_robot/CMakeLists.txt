cmake_minimum_required(VERSION 3.20)
project(lab3_maid_robot)

if(CMAKE_COMPILER_IS_GNUCXX OR CMAKE_CXX_COMPILER_ID MATCHES "Clang")
  add_compile_options(-Wall -Wextra -Wpedantic)
endif()

# find dependencies
find_package(ament_cmake REQUIRED)
find_package(smacc2 REQUIRED)
find_package(Boost COMPONENTS thread REQUIRED)
find_package(rclcpp REQUIRED)
find_package(behaviortree_cpp REQUIRED)
find_package(ament_index_cpp REQUIRED)

include_directories(include ${smacc2_INCLUDE_DIRS})

# SMACC2 state machine version
add_executable(robot_brain_fsm src/robot_brain_fsm.cpp)
target_link_libraries(robot_brain_fsm ${smacc2_LIBRARIES} ${Boost_LIBRARIES})

# BehaviorTree.CPP version
add_executable(robot_brain_bt src/robot_brain_bt.cpp)
target_link_libraries(robot_brain_bt
  rclcpp::rclcpp
  behaviortree_cpp::behaviortree_cpp
  ament_index_cpp::ament_index_cpp
)

install(TARGETS robot_brain_fsm robot_brain_bt DESTINATION lib/${PROJECT_NAME})
install(DIRECTORY include/ DESTINATION include)
install(DIRECTORY launch DESTINATION share/${PROJECT_NAME})
install(FILES behavior_tree.xml DESTINATION share/${PROJECT_NAME})

if(BUILD_TESTING)
  find_package(ament_lint_auto REQUIRED)
  # the following line skips the linter which checks for copyrights
  # comment the line when a copyright and license is added to all source files
  set(ament_cmake_copyright_FOUND TRUE)
  # the following line skips cpplint (only works in a git repo)
  # comment the line when this package is in a git repo and when
  # a copyright and license is added to all source files
  set(ament_cmake_cpplint_FOUND TRUE)
  ament_lint_auto_find_test_dependencies()
endif()

ament_package()

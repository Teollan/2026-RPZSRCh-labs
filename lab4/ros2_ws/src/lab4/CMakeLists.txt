cmake_minimum_required(VERSION 3.20)
project(lab4)

if(CMAKE_COMPILER_IS_GNUCXX OR CMAKE_CXX_COMPILER_ID MATCHES "Clang")
  add_compile_options(-Wall -Wextra -Wpedantic)
endif()

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(ament_cmake REQUIRED)
find_package(rclcpp REQUIRED)
find_package(std_msgs REQUIRED)
find_package(std_srvs REQUIRED)
find_package(rclcpp_components REQUIRED)

set(low_pass_filter_DEPS rclcpp::rclcpp rclcpp_components::component ${std_msgs_TARGETS})
set(battery_monitor_DEPS rclcpp::rclcpp rclcpp_components::component ${std_msgs_TARGETS} ${std_srvs_TARGETS})

# low-pass filter
add_library(low_pass_filter_component SHARED src/low_pass_filter_node.cpp)
target_include_directories(low_pass_filter_component PUBLIC
  $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
  $<INSTALL_INTERFACE:include>
)
target_link_libraries(low_pass_filter_component PUBLIC ${low_pass_filter_DEPS})
rclcpp_components_register_node(low_pass_filter_component
  PLUGIN "lab4::LowPassFilterNode" EXECUTABLE low_pass_filter_node)

# battery monitor
add_library(battery_monitor_component SHARED src/battery_monitor_node.cpp)
target_include_directories(battery_monitor_component PUBLIC
  $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
  $<INSTALL_INTERFACE:include>
)
target_link_libraries(battery_monitor_component PUBLIC ${battery_monitor_DEPS})
rclcpp_components_register_node(battery_monitor_component
  PLUGIN "lab4::BatteryMonitorNode" EXECUTABLE battery_monitor_node)

install(TARGETS low_pass_filter_component battery_monitor_component
  LIBRARY DESTINATION lib
  ARCHIVE DESTINATION lib
  RUNTIME DESTINATION bin
)
install(DIRECTORY launch DESTINATION share/${PROJECT_NAME})
install(DIRECTORY include/ DESTINATION include)

if(BUILD_TESTING)
  find_package(ament_cmake_gtest REQUIRED)
  find_package(ament_cmake_gmock REQUIRED)
  find_package(ament_cmake_ros REQUIRED)
  find_package(GTest REQUIRED)
  find_package(rtest REQUIRED)

  # low-pass filter
  ament_add_ros_isolated_gtest(low_pass_filter_node_test
    test/low_pass_filter_node.test.cpp src/low_pass_filter_node.cpp)
  target_include_directories(low_pass_filter_node_test PRIVATE include)
  target_link_libraries(low_pass_filter_node_test ${low_pass_filter_DEPS})
  target_compile_options(low_pass_filter_node_test PRIVATE -UNDEBUG)

  # battery monitor
  add_executable(battery_monitor_node_test
    test/battery_monitor_node.test.cpp src/battery_monitor_node.cpp)
  target_include_directories(battery_monitor_node_test PRIVATE include)
  target_link_libraries(battery_monitor_node_test
    ${battery_monitor_DEPS}
    rtest::publisher_mock
    rtest::subscription_mock
    rtest::service_mock
    rtest::timer_mock
    GTest::gmock_main
  )
  ament_add_gmock_test(battery_monitor_node_test
    RUNNER "${ament_cmake_ros_DIR}/run_test_isolated.py")

  find_package(ament_lint_auto REQUIRED)
  # the following line skips the linter which checks for copyrights
  # comment the line when a copyright and license is added to all source files
  set(ament_cmake_copyright_FOUND TRUE)
  # the following line skips cpplint (only works in a git repo)
  # comment the line when this package is in a git repo and when
  # a copyright and license is added to all source files
  set(ament_cmake_cpplint_FOUND TRUE)
  # skip uncrustify: the code follows its own brace style, not the ROS 2 one
  set(ament_cmake_uncrustify_FOUND TRUE)
  # skip xmllint: it fetches the package.xml schema over HTTP and hangs in the container
  set(ament_cmake_xmllint_FOUND TRUE)
  ament_lint_auto_find_test_dependencies()
endif()

ament_package()

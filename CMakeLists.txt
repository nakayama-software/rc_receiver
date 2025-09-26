cmake_minimum_required(VERSION 3.8)
project(rc_receiver)

if(CMAKE_COMPILER_IS_GNUCXX OR CMAKE_CXX_COMPILER_ID MATCHES "Clang")
  add_compile_options(-Wall -Wextra -Wpedantic)
endif()

# -------------------
# Dependencies
# -------------------
find_package(ament_cmake REQUIRED)
find_package(rclcpp REQUIRED)
find_package(std_msgs REQUIRED)
find_package(geometry_msgs REQUIRED)
find_package(rosidl_default_generators REQUIRED)
find_package(nlohmann_json REQUIRED)

# -------------------
# Message generation
# -------------------
rosidl_generate_interfaces(${PROJECT_NAME}
  "msg/Radio.msg"
)

ament_export_dependencies(rosidl_default_runtime)

# -------------------
# Executables
# -------------------
# Main receiver node
add_executable(rc_receiver_node src/rc_receiver_node.cpp)
ament_target_dependencies(rc_receiver_node
  rclcpp
  std_msgs
  nlohmann_json
)
rosidl_target_interfaces(rc_receiver_node
  ${PROJECT_NAME} "rosidl_typesupport_cpp")

# Radio → cmd_vel converter
add_executable(radio_to_cmdvel_node src/radio_to_cmdvel_node.cpp)
ament_target_dependencies(radio_to_cmdvel_node
  rclcpp
  geometry_msgs
)
rosidl_target_interfaces(radio_to_cmdvel_node
  ${PROJECT_NAME} "rosidl_typesupport_cpp")

# -------------------
# Installation
# -------------------
install(TARGETS
  rc_receiver_node
  radio_to_cmdvel_node
  DESTINATION lib/${PROJECT_NAME}
)

# -------------------
# Tests / linting
# -------------------
if(BUILD_TESTING)
  find_package(ament_lint_auto REQUIRED)
  set(ament_cmake_copyright_FOUND TRUE)
  set(ament_cmake_cpplint_FOUND TRUE)
  ament_lint_auto_find_test_dependencies()
endif()

ament_package()

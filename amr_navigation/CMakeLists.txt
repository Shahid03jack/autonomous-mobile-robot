cmake_minimum_required(VERSION 3.8)
project(amr_navigation)

# ── Compiler settings ──────────────────────────────────────────
# C++17 required for structured bindings and std::optional
if(CMAKE_COMPILER_IS_GNUCXX OR CMAKE_CXX_COMPILER_ID MATCHES "Clang")
  add_compile_options(-Wall -Wextra -Wpedantic)
endif()
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# ── Find dependencies ──────────────────────────────────────────
find_package(ament_cmake     REQUIRED)
find_package(rclcpp          REQUIRED)
find_package(rclcpp_action   REQUIRED)
find_package(nav2_msgs       REQUIRED)
find_package(geometry_msgs   REQUIRED)
find_package(tf2             REQUIRED)
find_package(tf2_geometry_msgs REQUIRED)
find_package(lifecycle_msgs  REQUIRED)

# ── mission_manager executable ─────────────────────────────────
add_executable(mission_manager
  src/mission_manager.cpp
)

# Tell compiler where to find mission_manager.hpp
target_include_directories(mission_manager
  PUBLIC
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
    $<INSTALL_INTERFACE:include>
)

# Link all ROS 2 dependencies to the executable
ament_target_dependencies(mission_manager
  rclcpp
  rclcpp_action
  nav2_msgs
  geometry_msgs
  tf2
  tf2_geometry_msgs
  lifecycle_msgs
)

# ── Install rules ──────────────────────────────────────────────

# Install the compiled binary
install(TARGETS mission_manager
  DESTINATION lib/${PROJECT_NAME}
)

# Install the header file
install(DIRECTORY include/
  DESTINATION include
)

# Install launch files
install(DIRECTORY launch/
  DESTINATION share/${PROJECT_NAME}/launch
)

# Install config files (waypoints.yaml)
install(DIRECTORY config/
  DESTINATION share/${PROJECT_NAME}/config
)

# ── Tests ──────────────────────────────────────────────────────
if(BUILD_TESTING)
  find_package(ament_lint_auto REQUIRED)
  ament_lint_auto_find_test_dependencies()
endif()

ament_package()
cmake_minimum_required(VERSION 3.8)
project(tf_seeker)

if(CMAKE_COMPILER_IS_GNUCXX OR CMAKE_CXX_COMPILER_ID MATCHES "Clang")
  add_compile_options(-Wall -Wextra -Wpedantic)
endif()

find_package(ament_cmake REQUIRED)
find_package(rclcpp REQUIRED)
find_package(geometry_msgs REQUIRED)
find_package(vision_msgs REQUIRED)
find_package(sensor_msgs REQUIRED)
find_package(tf2_geometry_msgs REQUIRED)
find_package(tf2 REQUIRED)
find_package(tf2_ros REQUIRED)

add_library(${PROJECT_NAME} SHARED
  src/tf_seeker/TFPublisherNode.cpp
  src/tf_seeker/TFSeekerNode.cpp
  src/tf_seeker/PIDController.cpp
  src/tf_seeker/Detection3DToTf.cpp
)
target_include_directories(${PROJECT_NAME} PUBLIC
  $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
  $<INSTALL_INTERFACE:include/${PROJECT_NAME}>
)
target_link_libraries(${PROJECT_NAME} PUBLIC
  rclcpp::rclcpp
  tf2::tf2
  tf2_ros::tf2_ros
  ${geometry_msgs_TARGETS}
  ${tf2_geometry_msgs_TARGETS}
  ${vision_msgs_TARGETS}
  ${sensor_msgs_TARGETS}
)

add_executable(tf_publisher src/tf_publisher.cpp)
target_link_libraries(tf_publisher ${PROJECT_NAME})

add_executable(seeker src/seeker.cpp)
target_link_libraries(seeker ${PROJECT_NAME})

add_executable(tf_3d src/detection3d_to_tf_main.cpp)
target_link_libraries(tf_3d ${PROJECT_NAME})

install(TARGETS
  ${PROJECT_NAME}
  tf_publisher
  seeker
  tf_3d
  EXPORT export_${PROJECT_NAME}
  ARCHIVE DESTINATION lib
  LIBRARY DESTINATION lib
  RUNTIME DESTINATION lib/${PROJECT_NAME}
)

install(DIRECTORY launch config worlds DESTINATION share/${PROJECT_NAME})

if(BUILD_TESTING)
  find_package(ament_lint_auto REQUIRED)
  set(ament_cmake_copyright_FOUND TRUE)
  set(ament_cmake_cpplint_FOUND TRUE)
  ament_lint_auto_find_test_dependencies()
endif()

ament_export_include_directories("include/${PROJECT_NAME}")
ament_export_libraries(${PROJECT_NAME})
ament_export_targets(export_${PROJECT_NAME})
ament_export_dependencies(
  rclcpp
  geometry_msgs
  tf2_geometry_msgs
  vision_msgs
  sensor_msgs
  tf2
  tf2_ros
)
ament_package()

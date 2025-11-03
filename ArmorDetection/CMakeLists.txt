cmake_minimum_required(VERSION 3.10)
project(armor_demo CXX)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_BUILD_TYPE Release)

find_package(OpenCV 4 REQUIRED)

add_executable(armor_demo src/main.cpp)
target_link_libraries(armor_demo PRIVATE ${OpenCV_LIBS})

# 关键：补上头文件包含路径（来自源码树）
target_include_directories(armor_demo PRIVATE
    /home/felix/opencv-4.5.4/modules/core/include
    /home/felix/opencv-4.5.4/modules/imgproc/include
    /home/felix/opencv-4.5.4/modules/highgui/include
    /home/felix/opencv-4.5.4/modules/videoio/include
    /home/felix/opencv-4.5.4/modules/features2d/include
    /home/felix/opencv-4.5.4/modules/calib3d/include
)

message(STATUS "OpenCV_VERSION = ${OpenCV_VERSION}")

target_link_libraries(armor_demo PRIVATE ${OpenCV_LIBS} opencv_calib3d)
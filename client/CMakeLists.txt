cmake_minimum_required(VERSION 3.16)

project(StudentCardsManager VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Find Qt5 components
find_package(Qt5 REQUIRED COMPONENTS
    Core
    Widgets
    Network
    Sql
)

# Enable automatic MOC, UI and RCC processing
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTOUIC ON)
set(CMAKE_AUTORCC ON)

# Define executable
add_executable(${PROJECT_NAME}
    main.cpp
    mainwindow.cpp
    mainwindow.ui
    connection.cpp
    addstudentdialog.cpp
    deletestudentdialog.cpp
    updatescholarshipdialog.cpp
    dormitorydialog.cpp
    groupviewdialog.cpp
    customreportdialog.cpp
    studentdata.h
    logindialog.cpp
    logindialog.h
    usermanagementdialog.cpp
    usermanagementdialog.h
    logviewdialog.cpp
    logviewdialog.h
    addstudentdialog.ui
    deletestudentdialog.ui
    updatescholarshipdialog.ui
    dormitorydialog.ui
    groupviewdialog.ui
    customreportdialog.h
)

# Link Qt libraries
target_link_libraries(${PROJECT_NAME}
    Qt5::Core
    Qt5::Widgets
    Qt5::Network
    Qt5::Sql
)

# Set properties for UI files
set_target_properties(${PROJECT_NAME} PROPERTIES
    WIN32_EXECUTABLE ON
    MACOSX_BUNDLE ON
)

# Include directories
target_include_directories(${PROJECT_NAME} PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}
)
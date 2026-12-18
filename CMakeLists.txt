cmake_minimum_required(VERSION 3.20)

project(nib LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE RelWithDebInfo)
endif()

set(CURSES_NEED_WIDE TRUE)
find_package(Curses REQUIRED)

add_executable(nib)

target_sources(
    nib
    PRIVATE

    src/Main.cpp

    src/Model/Buffer.cpp
    src/Model/Change.cpp
    src/Model/CommandLine.cpp
    src/Model/Document.cpp
    src/Model/DocumentManager.cpp
    src/Model/Editor.cpp
    src/Model/Keys.cpp
    src/Model/LastSearch.cpp
    src/Model/Observer.cpp
    src/Model/Region.cpp
    src/Model/Registers.cpp
    src/Model/Session.cpp
    src/Model/StatusLine.cpp
    src/Model/UndoHistory.cpp
    src/Model/Utf8.cpp

    src/View/CursesView.cpp
    src/View/Terminal.cpp
    src/View/Viewport.cpp

    src/Controller/Command.cpp
    src/Controller/CommandParser.cpp
    src/Controller/Controller.cpp
    src/Controller/CursesInput.cpp
    src/Controller/Input.cpp
    src/Controller/KeyStream.cpp
    src/Controller/Mode.cpp
    src/Controller/Motion.cpp
    src/Controller/Operators.cpp
)

target_include_directories(
    nib
    PRIVATE
    src
    ${CURSES_INCLUDE_DIRS}
)

target_link_libraries(
    nib
    PRIVATE
    ${CURSES_LIBRARIES}
)

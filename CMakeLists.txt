cmake_minimum_required(VERSION 3.10)
project(lab8_threads_dungeon)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Настройки для отладки и безопасности
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -Wall -Wextra -Wpedantic")
set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -Werror=return-type")
set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -Werror=maybe-uninitialized")

# Для многопоточности
set(THREADS_PREFER_PTHREAD_FLAG ON)
find_package(Threads REQUIRED)

# GoogleTest
include(FetchContent)
FetchContent_Declare(
  googletest
  GIT_REPOSITORY https://github.com/google/googletest.git
  GIT_TAG v1.15.0
  TLS_VERIFY false
)

set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
FetchContent_MakeAvailable(googletest)

# Исходные файлы
set(SOURCES
    src/dungeon.cpp
    src/factory.cpp
    src/npc.cpp
    src/observer.cpp
    src/point.cpp
    src/visitor.cpp
    src/os.cpp
)

set(HEADERS
    include/dungeon.h
    include/factory.h
    include/npc.h
    include/observer.h
    include/point.h
    include/visitor.h
    include/os.h
)

# Основная библиотека
add_library(dungeon_lib ${SOURCES})
target_include_directories(dungeon_lib PUBLIC include)
target_link_libraries(dungeon_lib PRIVATE Threads::Threads)

# Основная программа
add_executable(main main.cpp)
target_link_libraries(main PRIVATE dungeon_lib)

# Тесты
enable_testing()

# Тестовый исполняемый файл
add_executable(dungeon_tests 
    test/tests.cpp
    ${SOURCES}
)
target_include_directories(dungeon_tests PRIVATE include)
target_link_libraries(dungeon_tests 
    PRIVATE 
    gtest_main 
    gmock 
    Threads::Threads
)

add_test(NAME dungeon_tests COMMAND dungeon_tests)

# Установка
install(TARGETS main DESTINATION bin)
install(TARGETS dungeon_lib DESTINATION lib)
install(FILES ${HEADERS} DESTINATION include)

# Дополнительные цели
add_custom_target(run_main COMMAND ./main WORKING_DIRECTORY ${CMAKE_BINARY_DIR})
add_custom_target(run_tests COMMAND ./dungeon_tests WORKING_DIRECTORY ${CMAKE_BINARY_DIR})
add_custom_target(all_tests DEPENDS dungeon_tests)

# Опции сборки
option(BUILD_TESTS "Build tests" ON)
option(BUILD_EXAMPLES "Build examples" OFF)

if(BUILD_EXAMPLES)
    add_executable(example example.cpp)
    target_link_libraries(example PRIVATE dungeon_lib)
endif()
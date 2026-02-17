cmake_minimum_required(VERSION 3.23)
project(csv_median_calculator VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Опции сборки
option(BUILD_TESTING "Build tests" OFF)

# Настройки компилятора
if(MSVC)
    add_compile_options(/W4 /permissive-)
    add_compile_definitions(_CRT_SECURE_NO_WARNINGS)
else()
    add_compile_options(-Wall -Wextra -Wpedantic)
endif()

# Boost
# Используем предустановленный Boost или загружаем через FetchContent
include(FetchContent)
find_package(Boost QUIET COMPONENTS program_options accumulators)
if(NOT Boost_FOUND)
    message(STATUS "Boost не найден, загружаем через FetchContent...")
    FetchContent_Declare(
        Boost
        GIT_REPOSITORY https://github.com/boostorg/boost.git
        GIT_TAG boost-1.84.0
        GIT_SHALLOW TRUE
    )
    set(BOOST_ENABLE_CMAKE ON)
    FetchContent_MakeAvailable(Boost)
else()
    message(STATUS "Используется предустановленный Boost")
endif()

# toml++
FetchContent_Declare(
    tomlplusplus
    GIT_REPOSITORY https://github.com/marzer/tomlplusplus.git
    GIT_TAG v3.4.0
    GIT_SHALLOW TRUE
)
FetchContent_MakeAvailable(tomlplusplus)

# spdlog
FetchContent_Declare(
    spdlog
    GIT_REPOSITORY https://github.com/gabime/spdlog.git
    GIT_TAG v1.13.0
    GIT_SHALLOW TRUE
)
set(SPDLOG_BUILD_EXAMPLE OFF CACHE BOOL "" FORCE)
set(SPDLOG_BUILD_TESTS OFF CACHE BOOL "" FORCE)
FetchContent_MakeAvailable(spdlog)

# Исходные файлы
set(SOURCES
    src/main.cpp
    src/config_parser.cpp
    src/csv_reader.cpp
    src/median_calculator.cpp
)

set(HEADERS
    src/config_parser.hpp
    src/csv_reader.hpp
    src/median_calculator.hpp
)

# Исполняемый файл
add_executable(${PROJECT_NAME} ${SOURCES} ${HEADERS})

target_link_libraries(${PROJECT_NAME}
    PRIVATE
        Boost::boost
        Boost::program_options
        Boost::accumulators
        tomlplusplus::tomlplusplus
        spdlog::spdlog
)

target_include_directories(${PROJECT_NAME} PRIVATE src)

# Установка
install(TARGETS ${PROJECT_NAME} DESTINATION bin)

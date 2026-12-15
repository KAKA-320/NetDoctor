cmake_minimum_required(VERSION 3.16)

project(NetDoctor LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_executable(NetDoctor
    main.cpp
    cli.cpp
)

include(GNUInstallDirs)
install(TARGETS NetDoctor
    LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
)

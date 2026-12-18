cmake_minimum_required(VERSION 3.16)

project(NetDoctor LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_executable(NetDoctor
    main.cpp
    cli.cpp
    dns.cpp
)

if(WIN32)
    target_link_libraries(NetDoctor PRIVATE ws2_32)
endif()

include(CTest)
if(BUILD_TESTING)
    foreach(case IN ITEMS help short_help missing extra localhost ipv4 empty invalid)
        add_test(NAME ${case}
            COMMAND ${CMAKE_COMMAND} "-DAPP=$<TARGET_FILE:NetDoctor>" "-DCASE=${case}"
                    -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/cli.cmake")
    endforeach()
endif()

include(GNUInstallDirs)
install(TARGETS NetDoctor
    LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
)

cmake_minimum_required(VERSION 3.16)

project(NetDoctor LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_executable(NetDoctor
    main.cpp
    cli.cpp
)

if(WIN32)
    add_library(netdoctor_tcp STATIC tcp.cpp)
    target_include_directories(netdoctor_tcp PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
    target_link_libraries(netdoctor_tcp PRIVATE ws2_32)

    include(CTest)
    if(BUILD_TESTING)
        add_executable(tcp_test tests/tcp_test.cpp)
        target_link_libraries(tcp_test PRIVATE netdoctor_tcp ws2_32)
        foreach(case connected refused short_wait
                     bad_ip zero_port high_port bad_timeout
                     empty_ip invalid_ipv4 negative_timeout)
            add_test(NAME tcp_${case} COMMAND tcp_test ${case})
            set_tests_properties(tcp_${case} PROPERTIES TIMEOUT 12)
        endforeach()
    endif()
endif()

include(GNUInstallDirs)
install(TARGETS NetDoctor
    LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
)

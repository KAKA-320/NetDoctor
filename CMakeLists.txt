cmake_minimum_required(VERSION 3.16)

project(NetDoctor LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_library(netdoctor_dns STATIC dns.cpp)
target_include_directories(netdoctor_dns PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
if(WIN32)
    target_link_libraries(netdoctor_dns PRIVATE ws2_32)
endif()

add_library(netdoctor_diagnostics STATIC diagnostics.cpp)
target_link_libraries(netdoctor_diagnostics PUBLIC netdoctor_dns)

if(WIN32)
    add_library(netdoctor_tcp STATIC tcp.cpp)
    target_include_directories(netdoctor_tcp PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
    target_link_libraries(netdoctor_tcp PRIVATE ws2_32)
    target_link_libraries(netdoctor_diagnostics PUBLIC netdoctor_tcp)
endif()

add_library(netdoctor_report STATIC report.cpp)
target_include_directories(netdoctor_report PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})

add_executable(NetDoctor main.cpp cli.cpp)
target_link_libraries(NetDoctor PRIVATE netdoctor_diagnostics netdoctor_report)

include(GNUInstallDirs)
install(TARGETS NetDoctor
    LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
)

include(CTest)
if(BUILD_TESTING)
    if(WIN32)
        add_executable(tcp_test tests/tcp_test.cpp)
        target_link_libraries(tcp_test PRIVATE netdoctor_diagnostics ws2_32)
        foreach(case connected refused short_wait
                     bad_ip zero_port high_port bad_timeout
                     empty_ip invalid_ipv4 negative_timeout
                     dns_connected dns_refused)
            add_test(NAME tcp_${case} COMMAND tcp_test ${case})
            set_tests_properties(tcp_${case} PROPERTIES TIMEOUT 12)
        endforeach()
    endif()

    add_executable(dns_test tests/dns_test.cpp)
    target_link_libraries(dns_test PRIVATE netdoctor_dns)
    add_test(NAME dns_result COMMAND dns_test)

    add_executable(report_test tests/report_test.cpp)
    target_link_libraries(report_test PRIVATE netdoctor_report)
    add_test(NAME report_format COMMAND report_test)

    foreach(case IN ITEMS save failed_dns existing_file missing_directory)
        add_test(NAME report_${case}
            COMMAND ${CMAKE_COMMAND} "-DAPP=$<TARGET_FILE:NetDoctor>" "-DCASE=${case}"
                    -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/report.cmake")
    endforeach()

    foreach(case IN ITEMS help short_help missing extra localhost ipv4 empty invalid
                          skip_tcp missing_port zero_port high_port malformed_port
                          bad_timeout large_timeout timeout_only duplicate_port
                          duplicate_timeout unknown_option host_whitespace
                          missing_output duplicate_output option_as_path empty_output)
        add_test(NAME ${case}
            COMMAND ${CMAKE_COMMAND} "-DAPP=$<TARGET_FILE:NetDoctor>" "-DCASE=${case}"
                    -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/cli.cmake")
    endforeach()
endif()

find_package(Qt6 REQUIRED COMPONENTS Test)

foreach(name tst_youtube tst_client tst_storage tst_player)
    qt_add_executable(${name} ${name}.cpp)
    target_link_libraries(${name} PRIVATE draiver_core Qt6::Test)
    add_test(NAME ${name} COMMAND ${name})
endforeach()

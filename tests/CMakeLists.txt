find_package(Qt6 6.8 REQUIRED COMPONENTS Test)
find_program(DBUS_RUN_SESSION dbus-run-session REQUIRED)

qt_add_executable(tst_portal tst_portal.cpp)
target_link_libraries(tst_portal PRIVATE
    glacierportalcore
    Qt6::Test
)

# A private session bus for each run
add_test(NAME portal COMMAND ${DBUS_RUN_SESSION} -- $<TARGET_FILE:tst_portal>)
set_tests_properties(portal PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen")

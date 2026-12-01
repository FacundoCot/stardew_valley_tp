target_sources(taller_tests PRIVATE
    protocol_test.cpp
    ../client_src/client_protocol.cpp
    ../server_src/server_protocol.cpp
    ../server_src/client_action.cpp
)

add_test(NAME protocol_tests COMMAND taller_tests)

set_tests_properties(protocol_tests PROPERTIES TIMEOUT 15)
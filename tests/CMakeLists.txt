add_executable(luna_tests
    test_main.cpp
    test_path.cpp
    test_memory.cpp
    test_parser.cpp
    test_apps.cpp
    test_session.cpp
    test_tools.cpp
    test_files.cpp
    test_config.cpp
    test_commands.cpp
    test_misc.cpp
    test_secrets.cpp
    ${CMAKE_SOURCE_DIR}/src/tools/path_guard.cpp
    ${CMAKE_SOURCE_DIR}/src/memory/memory.cpp
    ${CMAKE_SOURCE_DIR}/src/memory/sessions.cpp
    ${CMAKE_SOURCE_DIR}/src/utils/string_utils.cpp
    ${CMAKE_SOURCE_DIR}/src/utils/config.cpp
    ${CMAKE_SOURCE_DIR}/src/utils/log.cpp
    ${CMAKE_SOURCE_DIR}/src/app/chat_session.cpp
    ${CMAKE_SOURCE_DIR}/src/app/commands.cpp
    ${CMAKE_SOURCE_DIR}/src/app/session_commands.cpp
    ${CMAKE_SOURCE_DIR}/src/tools/tool_registry.cpp
    ${CMAKE_SOURCE_DIR}/src/tools/permission.cpp
    ${CMAKE_SOURCE_DIR}/src/auth/totp.cpp
    # split_message (dipakai format Telegram) ada di telegram_client.cpp
    ${CMAKE_SOURCE_DIR}/src/telegram/telegram_client.cpp
    ${CMAKE_SOURCE_DIR}/src/utils/http.cpp
)

target_include_directories(luna_tests PRIVATE
    ${CMAKE_SOURCE_DIR}/src
    ${CMAKE_SOURCE_DIR}/third_party
)
target_include_directories(luna_tests SYSTEM PRIVATE
    ${CMAKE_SOURCE_DIR}/third_party/doctest
    ${CMAKE_SOURCE_DIR}/third_party/FTXUI/include
)
# add_app.hpp memakai menu FTXUI
target_link_libraries(luna_tests PRIVATE
    SQLiteCpp
    ftxui::screen
    ftxui::dom
    ftxui::component
    CURL::libcurl
    Threads::Threads
)

if(MSVC)
    target_compile_options(luna_tests PRIVATE /W4)
else()
    target_compile_options(luna_tests PRIVATE -Wall -Wextra -Wpedantic)
endif()

if(WIN32)
    target_link_libraries(luna_tests PRIVATE bcrypt ole32)
endif()

add_test(NAME luna_tests COMMAND luna_tests)
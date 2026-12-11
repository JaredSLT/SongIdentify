cmake_minimum_required(VERSION 3.16)
project(SongIdentify C)

set(CMAKE_C_STANDARD 99)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)

add_compile_options(-Wall -Wextra -Wpedantic)

add_library(songid STATIC
    src/json.c
    src/proc.c
    src/fpcalc.c
    src/decode.c
)
target_include_directories(songid PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/src)

add_executable(songidentify src/main.c)
target_link_libraries(songidentify PRIVATE songid)

find_package(PkgConfig REQUIRED)
pkg_check_modules(CMOCKA REQUIRED IMPORTED_TARGET cmocka)

enable_testing()
add_executable(songid_tests tests/test_songid.c)
target_link_libraries(songid_tests PRIVATE songid PkgConfig::CMOCKA)
target_compile_definitions(songid_tests PRIVATE
    SONGID_FIXTURE_FPCALC="${CMAKE_SOURCE_DIR}/tests/fixtures/fake_fpcalc.sh")
add_test(NAME songid_tests COMMAND songid_tests)

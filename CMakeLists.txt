cmake_minimum_required(VERSION 3.16)
project(CSC200_Klondike_Solitaire LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Core C++17 Klondike Solitaire engine library (shared by native tests and WASM)
add_library(solitaire_core STATIC
    backend/src/Card.cpp
    backend/src/Deck.cpp
    backend/src/Tableau.cpp
    backend/src/Foundation.cpp
    backend/src/GameEngine.cpp
)

target_include_directories(solitaire_core PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/backend/include
)

if(MSVC)
    target_compile_options(solitaire_core PRIVATE /W4)
else()
    target_compile_options(solitaire_core PRIVATE -Wall -Wextra -Wpedantic)
endif()

# ----------------------------------------------------------------------------
# WebAssembly target (built when invoked via `emcmake cmake ...`)
# ----------------------------------------------------------------------------
if(EMSCRIPTEN)
    add_executable(solitaire_wasm
        backend/src/bindings.cpp
    )
    target_link_libraries(solitaire_wasm PRIVATE solitaire_core)

    set(WASM_OUTPUT_DIR "${CMAKE_CURRENT_SOURCE_DIR}/frontend/public/wasm")
    file(MAKE_DIRECTORY "${WASM_OUTPUT_DIR}")

    set_target_properties(solitaire_wasm PROPERTIES
        OUTPUT_NAME "solitaire"
        SUFFIX ".js"
        RUNTIME_OUTPUT_DIRECTORY "${WASM_OUTPUT_DIR}"
    )

    target_link_options(solitaire_wasm PRIVATE
        "-lembind"
        "-sMODULARIZE=1"
        "-sEXPORT_ES6=1"
        "-sEXPORT_NAME=createSolitaireModule"
        "-sENVIRONMENT=web,node"
        "-sALLOW_MEMORY_GROWTH=1"
        "-sNO_EXIT_RUNTIME=1"
    )
else()
    # ------------------------------------------------------------------------
    # Native build & CTest automated unit tests
    # ------------------------------------------------------------------------
    include(CTest)
    if(BUILD_TESTING)
        set(SOLITAIRE_TESTS
            test_card
            test_deck
            test_stack
            test_queue
            test_linkedlist
            test_hashmap
            test_game
            test_undo_redo
        )

        foreach(TEST_NAME IN LISTS SOLITAIRE_TESTS)
            add_executable(${TEST_NAME}
                tests/test_main.cpp
                tests/${TEST_NAME}.cpp
            )
            target_link_libraries(${TEST_NAME} PRIVATE solitaire_core)
            target_include_directories(${TEST_NAME} PRIVATE
                ${CMAKE_CURRENT_SOURCE_DIR}/tests
            )
            if(NOT MSVC)
                target_compile_options(${TEST_NAME} PRIVATE -Wall -Wextra -Wpedantic)
            endif()
            add_test(NAME ${TEST_NAME} COMMAND ${TEST_NAME})
        endforeach()
    endif()
endif()

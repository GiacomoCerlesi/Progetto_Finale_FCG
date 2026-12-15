cmake_minimum_required(VERSION 3.28)
# GLM dichiara una versione minima di CMake molto vecchia: con CMake 4 serve questa riga
set(CMAKE_POLICY_VERSION_MINIMUM 3.5 CACHE STRING "Minimum policy version for all subprojects")

project(ProgettoFinaleFCG LANGUAGES CXX)

# tutti gli eseguibili delle tappe finiscono in build/bin
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin)

include(FetchContent)


############################
### Library dependencies ###
############################

FetchContent_Declare(SFML
    GIT_REPOSITORY https://github.com/SFML/SFML.git
    GIT_TAG 3.0.2
    GIT_SHALLOW ON
    EXCLUDE_FROM_ALL
    SYSTEM)
FetchContent_MakeAvailable(SFML)

FetchContent_Declare(glm
    GIT_REPOSITORY https://github.com/g-truc/glm.git
    GIT_TAG 1.0.3
    GIT_SHALLOW ON
    SYSTEM)
FetchContent_MakeAvailable(glm)

# cgltf (dalla Tappa 06): lettore di file glTF 2.0 in un solo header, licenza MIT.
# Non ha un CMakeLists.txt da usare: basta scaricarlo e aggiungerne la cartella agli include.
FetchContent_Declare(cgltf
    GIT_REPOSITORY https://github.com/jkuhlmann/cgltf.git
    GIT_TAG v1.15
    GIT_SHALLOW ON
)
FetchContent_MakeAvailable(cgltf)

# stb_easy_font (dalla Tappa 08): scritte a schermo senza file di font né texture, un solo
# header di pubblico dominio. stb non ha versioni numerate: si fissa un commit preciso.
FetchContent_Declare(stb
    GIT_REPOSITORY https://github.com/nothings/stb.git
    GIT_TAG 6b5799bae8a1fe3792691ef4b72ae26434c3e799
)
FetchContent_MakeAvailable(stb)

find_package(OpenGL REQUIRED)


##########################################
### Impostazioni comuni a tutte le tappe ###
##########################################

add_library(common INTERFACE)
target_compile_features(common INTERFACE cxx_std_20)
target_compile_options(common INTERFACE
    $<$<OR:$<CXX_COMPILER_ID:Clang>,$<CXX_COMPILER_ID:AppleClang>,$<CXX_COMPILER_ID:GNU>>: -Wall -Wextra -Wpedantic -DGL_SILENCE_DEPRECATION>
    $<$<CXX_COMPILER_ID:MSVC>: /W4>
)
# permette a tutte le tappe di scrivere #include "glad/gl.h"
target_include_directories(common INTERFACE ${CMAKE_SOURCE_DIR})
target_link_libraries(common INTERFACE SFML::Window OpenGL::GL glm::glm-header-only)


##############
### Tappe ###
##############

add_executable(Tappa01 Tappa01/main.cpp)
target_link_libraries(Tappa01 PRIVATE common)

# dalla Tappa 02 serve anche il modulo Graphics di SFML, per leggere le immagini (sf::Image)
add_executable(Tappa02 Tappa02/main.cpp)
target_link_libraries(Tappa02 PRIVATE common SFML::Graphics)

add_executable(Tappa03 Tappa03/main.cpp)
target_link_libraries(Tappa03 PRIVATE common SFML::Graphics)

add_executable(Tappa04 Tappa04/main.cpp)
target_link_libraries(Tappa04 PRIVATE common SFML::Graphics)

add_executable(Tappa05 Tappa05/main.cpp)
target_link_libraries(Tappa05 PRIVATE common SFML::Graphics)

# dalla Tappa 06 serve anche cgltf, per leggere i modelli 3D (SYSTEM: niente avvisi dal suo codice)
add_executable(Tappa06 Tappa06/main.cpp)
target_link_libraries(Tappa06 PRIVATE common SFML::Graphics)
target_include_directories(Tappa06 SYSTEM PRIVATE ${cgltf_SOURCE_DIR})

add_executable(Tappa07 Tappa07/main.cpp)
target_link_libraries(Tappa07 PRIVATE common SFML::Graphics)
target_include_directories(Tappa07 SYSTEM PRIVATE ${cgltf_SOURCE_DIR})

add_executable(Tappa08 Tappa08/main.cpp)
target_link_libraries(Tappa08 PRIVATE common SFML::Graphics)
target_include_directories(Tappa08 SYSTEM PRIVATE ${cgltf_SOURCE_DIR} ${stb_SOURCE_DIR})

add_executable(Tappa09 Tappa09/main.cpp)
target_link_libraries(Tappa09 PRIVATE common SFML::Graphics)
target_include_directories(Tappa09 SYSTEM PRIVATE ${cgltf_SOURCE_DIR} ${stb_SOURCE_DIR})

add_executable(Tappa10 Tappa10/main.cpp)
target_link_libraries(Tappa10 PRIVATE common SFML::Graphics)
target_include_directories(Tappa10 SYSTEM PRIVATE ${cgltf_SOURCE_DIR} ${stb_SOURCE_DIR})

add_executable(Tappa11 Tappa11/main.cpp)
target_link_libraries(Tappa11 PRIVATE common SFML::Graphics)
target_include_directories(Tappa11 SYSTEM PRIVATE ${cgltf_SOURCE_DIR} ${stb_SOURCE_DIR})
add_executable(Tappa12 Tappa12/main.cpp)
# dalla sottotappa 12/2 anche il modulo audio di SFML (suono del treno)
target_link_libraries(Tappa12 PRIVATE common SFML::Graphics SFML::Audio)
target_include_directories(Tappa12 SYSTEM PRIVATE ${cgltf_SOURCE_DIR} ${stb_SOURCE_DIR})

cmake_minimum_required(VERSION 3.20)
project(SG01_2_Etudiant2 CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# ------------------------------------------------------------
# Dépendance : SQLite3
# Installer sous Debian/Ubuntu : sudo apt install libsqlite3-dev
# ------------------------------------------------------------
find_package(SQLite3 QUIET)

if(NOT TARGET SQLite3::SQLite3)
    # Fallback manuel : find_library + find_path (pas besoin de pkg-config)
    find_library(SQLITE3_LIB NAMES sqlite3 REQUIRED)
    find_path(SQLITE3_INC NAMES sqlite3.h REQUIRED)
    add_library(SQLite3::SQLite3 INTERFACE IMPORTED)
    target_include_directories(SQLite3::SQLite3 INTERFACE ${SQLITE3_INC})
    target_link_libraries(SQLite3::SQLite3 INTERFACE ${SQLITE3_LIB})
    message(STATUS "SQLite3 via find_library : ${SQLITE3_LIB}")
else()
    message(STATUS "SQLite3 via find_package : ${SQLite3_VERSION}")
endif()

# ------------------------------------------------------------
# Sources partagées entre les deux exécutables
# ------------------------------------------------------------
set(SOURCES_COMMUNES
    src/LecteurPhysique.cpp
    src/LecteurPhysiqueDistant.cpp
    src/ConfigReseau.cpp
    src/BDD.cpp
    src/JsonUtil.cpp
)

# ------------------------------------------------------------
# Exécutable : master
# Réalise UC3 (visualiser), UC4 (rechercher), UC5 (enregistrer)
# ------------------------------------------------------------
add_executable(master
    master_main.cpp
        src/DecouverteReseau.cpp
    ${SOURCES_COMMUNES}
)
target_include_directories(master PRIVATE include)
target_link_libraries(master PRIVATE SQLite3::SQLite3)

# ------------------------------------------------------------
# Exécutable : lecteur
# Répond aux requêtes de découverte multicast du Master
# ------------------------------------------------------------
add_executable(lecteur
    lecteur_main.cpp
    src/LecteurPhysiqueLocal.cpp
    ${SOURCES_COMMUNES}
)
target_include_directories(lecteur PRIVATE include)
target_link_libraries(lecteur PRIVATE SQLite3::SQLite3)

# ------------------------------------------------------------
# Tests unitaires V1 – 46 assertions (JsonUtil, LecteurPhysiqueDistant,
#                                       ConfigReseau, BDD, DecouverteurReseau)
# Prérequis : libsqlite3-dev  (sudo apt install libsqlite3-dev)
#
# Dans CLion : Build → test_unitaire, puis Run → test_unitaire
# En ligne de commande :
#   cmake -B build && cmake --build build --target test_unitaire
#   ./build/test_unitaire
# ------------------------------------------------------------
enable_testing()

add_executable(test_unitaire
    tests/test_unitaire.cpp
    src/JsonUtil.cpp
    src/LecteurPhysique.cpp
    src/LecteurPhysiqueDistant.cpp
    src/ConfigReseau.cpp
    src/BDD.cpp
        src/DecouverteReseau.cpp
)
target_include_directories(test_unitaire PRIVATE include)
target_link_libraries(test_unitaire PRIVATE SQLite3::SQLite3)

# Enregistrement CTest (CLion → onglet "Run" avec ✓ vert par test)
add_test(NAME SG01_Tests_Unitaires COMMAND test_unitaire)

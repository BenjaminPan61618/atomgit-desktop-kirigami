cmake_minimum_required(VERSION 3.16)
project(atomgit-desktop VERSION 0.1.5 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)

find_package(Qt5 5.15 REQUIRED COMPONENTS Core Gui Widgets Quick QuickControls2)

find_program(LUPDATE_EXECUTABLE NAMES lupdate lupdate-qt5)
find_program(LRELEASE_EXECUTABLE NAMES lrelease lrelease-qt5)

set(QML_SOURCES
    qml/main.qml
    qml/SetupPage.qml
    qml/ReposPage.qml
    qml/RepoDetailPage.qml
    qml/ListTab.qml
    qml/CodeTab.qml
    qml/NotificationsPage.qml
    qml/CloneDialog.qml
    qml/ChangesPage.qml
    qml/SettingsPage.qml
    qml/AppearanceSettingsPage.qml
    qml/ProxySettingsPage.qml
    qml/NetworkSettingsPage.qml
    qml/CloneSettingsPage.qml
    qml/LanguageSettingsPage.qml
    qml/AboutPage.qml
    qml/Format.js)

set(CXX_SOURCES
    src/main.cpp
    src/agclibridge.cpp
    src/agclibridge.h
    src/gitbridge.cpp
    src/gitbridge.h
    src/netenv.cpp
    src/netenv.h
    src/settingsbridge.cpp
    src/settingsbridge.h
    src/syntaxhighlighter.cpp
    src/syntaxhighlighter.h)

# Translations: run lupdate to refresh .ts from sources, then lrelease to .qm.
set(TS_FILES
    ${CMAKE_CURRENT_SOURCE_DIR}/i18n/atomgit-desktop_zh_CN.ts
    ${CMAKE_CURRENT_SOURCE_DIR}/i18n/atomgit-desktop_en.ts)

set(QM_FILES "")
if(LUPDATE_EXECUTABLE AND LRELEASE_EXECUTABLE)
    foreach(TS_FILE ${TS_FILES})
        get_filename_component(TS_NAME ${TS_FILE} NAME_WE)
        set(QM_FILE ${CMAKE_CURRENT_BINARY_DIR}/${TS_NAME}.qm)
        add_custom_command(
            OUTPUT ${QM_FILE}
            COMMAND ${LUPDATE_EXECUTABLE} -no-obsolete
                    ${CMAKE_CURRENT_SOURCE_DIR}/qml ${CMAKE_CURRENT_SOURCE_DIR}/src
                    -ts ${TS_FILE}
            COMMAND ${LRELEASE_EXECUTABLE} ${TS_FILE} -qm ${QM_FILE}
            DEPENDS ${QML_SOURCES} ${CXX_SOURCES} ${TS_FILE}
            COMMENT "Updating translations for ${TS_NAME}")
        list(APPEND QM_FILES ${QM_FILE})
    endforeach()
    add_custom_target(translations ALL DEPENDS ${QM_FILES})
else()
    message(WARNING "lupdate/lrelease not found; building without translations")
endif()

# Generate a qrc embedding the compiled .qm files under /i18n.
set(I18N_QRC ${CMAKE_CURRENT_BINARY_DIR}/i18n.qrc)
file(WRITE ${I18N_QRC} "<RCC>\n    <qresource prefix=\"/i18n\">\n")
foreach(QM_FILE ${QM_FILES})
    get_filename_component(QM_NAME ${QM_FILE} NAME)
    file(APPEND ${I18N_QRC} "        <file alias=\"${QM_NAME}\">${QM_FILE}</file>\n")
endforeach()
file(APPEND ${I18N_QRC} "    </qresource>\n</RCC>\n")

add_executable(atomgit-desktop
    ${CXX_SOURCES}
    qml/qml.qrc
    ${I18N_QRC}
    ${QM_FILES})

if(TARGET translations)
    add_dependencies(atomgit-desktop translations)
endif()

target_compile_definitions(atomgit-desktop PRIVATE
    ATOMGIT_DESKTOP_VERSION="${PROJECT_VERSION}")

target_link_libraries(atomgit-desktop
    Qt5::Core Qt5::Gui Qt5::Widgets Qt5::Quick Qt5::QuickControls2)

install(TARGETS atomgit-desktop RUNTIME DESTINATION bin)

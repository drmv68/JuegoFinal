cmake_minimum_required(VERSION 3.16)

project(ScoobyCartagena LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)

if(MSVC)
    add_compile_options(/utf-8)
endif()

if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Release)
endif()

find_package(Qt6 REQUIRED COMPONENTS Widgets Multimedia)

include_directories(logica interfaz)

file(GLOB_RECURSE FUENTES_LOGICA CONFIGURE_DEPENDS logica/*.cpp)
file(GLOB_RECURSE FUENTES_INTERFAZ CONFIGURE_DEPENDS interfaz/*.cpp)
file(GLOB_RECURSE CABECERAS_LOGICA CONFIGURE_DEPENDS logica/*.h logica/*.hpp)
file(GLOB_RECURSE CABECERAS_INTERFAZ CONFIGURE_DEPENDS interfaz/*.h interfaz/*.hpp)

# Mostrar los archivos del proyecto, incluidas las cabeceras, en el IDE.
source_group(TREE "${CMAKE_CURRENT_SOURCE_DIR}" FILES
    ${FUENTES_LOGICA} ${CABECERAS_LOGICA}
    ${FUENTES_INTERFAZ} ${CABECERAS_INTERFAZ}
)

qt_add_resources(RECURSOS_COMPILADOS recursos_estaticos/recursos.qrc)

add_executable(ScoobyCartagena
    main.cpp
    ${FUENTES_LOGICA}
    ${CABECERAS_LOGICA}
    ${FUENTES_INTERFAZ}
    ${CABECERAS_INTERFAZ}
    ${RECURSOS_COMPILADOS}
)

option(EXIGIR_RECURSOS_GRAFICOS "Rechazar compilacion sin el paquete grafico aprobado" OFF)
if(EXIGIR_RECURSOS_GRAFICOS AND NOT EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/recursos_estaticos/recursos_graficos.qrc")
    message(FATAL_ERROR "Falta importar Recursos_graficos_integracion_final.zip antes de la entrega.")
endif()
if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/recursos_estaticos/recursos_graficos.qrc")
    qt_add_resources(RECURSOS_GRAFICOS_COMPILADOS recursos_estaticos/recursos_graficos.qrc)
    target_sources(ScoobyCartagena PRIVATE ${RECURSOS_GRAFICOS_COMPILADOS})
endif()

if(WIN32)
    enable_language(RC)
    configure_file(recursos_estaticos/icono_windows.rc.in "${CMAKE_CURRENT_BINARY_DIR}/icono_windows.rc" @ONLY)
    target_sources(ScoobyCartagena PRIVATE "${CMAKE_CURRENT_BINARY_DIR}/icono_windows.rc")
    set_target_properties(ScoobyCartagena PROPERTIES WIN32_EXECUTABLE TRUE)
endif()

target_link_libraries(ScoobyCartagena PRIVATE Qt6::Widgets Qt6::Multimedia)

include(GNUInstallDirs)
install(TARGETS ScoobyCartagena
    LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
)

option(PRUEBAS_DE_INTERFAZ "Compilar pruebas integradas de GUI" OFF)
if(PRUEBAS_DE_INTERFAZ)
    enable_testing()
    add_executable(PruebasInterfaz pruebas/interfaz.cpp ${FUENTES_LOGICA} ${CABECERAS_LOGICA} ${FUENTES_INTERFAZ} ${CABECERAS_INTERFAZ} ${RECURSOS_COMPILADOS} ${RECURSOS_GRAFICOS_COMPILADOS})
    target_link_libraries(PruebasInterfaz PRIVATE Qt6::Widgets Qt6::Multimedia)
    if(RECURSOS_GRAFICOS_COMPILADOS)
        target_compile_definitions(PruebasInterfaz PRIVATE RECURSOS_GRAFICOS_PRESENTES)
    endif()
    add_test(NAME interfaz_real COMMAND PruebasInterfaz)
    set_tests_properties(interfaz_real PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen" TIMEOUT 20)
endif()

option(PRUEBAS_DE_RENDIMIENTO "Medir simulacion y dibujo con recursos definitivos" OFF)
if(PRUEBAS_DE_RENDIMIENTO)
    if(NOT RECURSOS_GRAFICOS_COMPILADOS)
        message(FATAL_ERROR "Las pruebas de rendimiento requieren los graficos definitivos.")
    endif()
    add_executable(PruebasRendimiento pruebas/rendimiento.cpp ${FUENTES_LOGICA} ${CABECERAS_LOGICA} ${FUENTES_INTERFAZ} ${CABECERAS_INTERFAZ} ${RECURSOS_COMPILADOS} ${RECURSOS_GRAFICOS_COMPILADOS})
    target_link_libraries(PruebasRendimiento PRIVATE Qt6::Widgets Qt6::Multimedia)
endif()

cmake_minimum_required(VERSION 3.25)

project(Bilancio
    VERSION 0.5.0
    DESCRIPTION "App personale per il bilancio"
    LANGUAGES CXX)

# Codice versione di Android ricavato dalla versione: 0.4.4 -> 404, 1.2.3 -> 10203.
# Cresce da solo a ogni rilascio, purché MINOR e PATCH restino sotto 100.
math(EXPR BILANCIO_CODICE_VERSIONE
    "${PROJECT_VERSION_MAJOR} * 10000 + ${PROJECT_VERSION_MINOR} * 100 + ${PROJECT_VERSION_PATCH}")

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

find_package(Qt6 6.12 REQUIRED COMPONENTS Quick QuickControls2 Sql)

qt_standard_project_setup(REQUIRES 6.12)

# Avvisi del compilatore per tutti i target del progetto.
function(bilancio_imposta_avvisi target)
    if(MSVC)
        target_compile_options(${target} PRIVATE /W4 /permissive- /utf-8)
    else()
        target_compile_options(${target} PRIVATE -Wall -Wextra -Wpedantic)
    endif()
endfunction()

# Dominio: C++ puro, nessuna dipendenza da Qt (non vede nemmeno gli header di Qt).
add_library(bilancio_dominio STATIC
    src/dominio/benzina.cpp
    src/dominio/benzina.h
    src/dominio/calcolosaldi.cpp
    src/dominio/salvadanai.cpp
    src/dominio/salvadanai.h
    src/dominio/calcolosaldi.h
    src/dominio/data.cpp
    src/dominio/data.h
    src/dominio/denaro.cpp
    src/dominio/denaro.h
    src/dominio/entita.cpp
    src/dominio/entita.h
    src/dominio/investimenti.cpp
    src/dominio/investimenti.h
    src/dominio/orologio.h
    src/dominio/regolemovimento.cpp
    src/dominio/regolemovimento.h
    src/dominio/repository.h
    src/dominio/ricorrenze.cpp
    src/dominio/ricorrenze.h
    src/dominio/testo.cpp
    src/dominio/testo.h
)
target_include_directories(bilancio_dominio PUBLIC src)
set_target_properties(bilancio_dominio PROPERTIES AUTOMOC OFF AUTOUIC OFF AUTORCC OFF)
bilancio_imposta_avvisi(bilancio_dominio)

# Dati: SQLite tramite QtSql, migrazioni e implementazione dei repository.
add_library(bilancio_dati STATIC
    src/dati/archiviosqlite.cpp
    src/dati/archiviosqlite.h
    src/dati/migrazioni.cpp
    src/dati/migrazioni.h
    src/dati/orologiosistema.cpp
    src/dati/orologiosistema.h
    src/dati/repositorysqlite.cpp
    src/dati/repositorysqlite.h
    src/dati/utilsql.cpp
    src/dati/utilsql.h
)
target_link_libraries(bilancio_dati PUBLIC bilancio_dominio Qt6::Core Qt6::Sql)
bilancio_imposta_avvisi(bilancio_dati)

# Servizi applicativi (casi d'uso): C++ puro, parlano col dominio e con le interfacce dei repository.
add_library(bilancio_servizi STATIC
    src/servizi/serviziosalvadanai.cpp
    src/servizi/serviziosalvadanai.h
    src/servizi/serviziobenzina.cpp
    src/servizi/serviziobenzina.h
    src/servizi/serviziobackup.cpp
    src/servizi/serviziobackup.h
    src/servizi/servizioesportazionecsv.cpp
    src/servizi/servizioesportazionecsv.h
    src/servizi/serviziocategorie.cpp
    src/servizi/serviziocategorie.h
    src/servizi/serviziodatiesempio.cpp
    src/servizi/serviziodatiesempio.h
    src/servizi/serviziinvestimenti.cpp
    src/servizi/serviziinvestimenti.h
    src/servizi/serviziomovimenti.cpp
    src/servizi/serviziomovimenti.h
    src/servizi/servizioprovacalcoli.cpp
    src/servizi/servizioprovacalcoli.h
    src/servizi/serviziriconciliazione.cpp
    src/servizi/serviziriconciliazione.h
    src/servizi/servizioricorrenze.cpp
    src/servizi/servizioricorrenze.h
    src/servizi/serviziosaldi.cpp
    src/servizi/serviziosaldi.h
    src/servizi/serviziostato.cpp
    src/servizi/serviziostato.h
)
target_link_libraries(bilancio_servizi PUBLIC bilancio_dominio)
set_target_properties(bilancio_servizi PROPERTIES AUTOMOC OFF AUTOUIC OFF AUTORCC OFF)
bilancio_imposta_avvisi(bilancio_servizi)

qt_add_executable(bilancio
    src/main.cpp
    src/viewmodel/salvadanaioviewmodel.cpp
    src/viewmodel/salvadanaioviewmodel.h
    src/viewmodel/salvadanaiviewmodel.cpp
    src/viewmodel/salvadanaiviewmodel.h
    src/viewmodel/backupautomaticoviewmodel.cpp
    src/viewmodel/backupautomaticoviewmodel.h
    src/viewmodel/benzinaviewmodel.cpp
    src/viewmodel/benzinaviewmodel.h
    src/viewmodel/categorieviewmodel.cpp
    src/viewmodel/categorieviewmodel.h
    src/viewmodel/contimodulo.h
    src/viewmodel/formato.h
    src/viewmodel/homeviewmodel.cpp
    src/viewmodel/homeviewmodel.h
    src/viewmodel/investimentiviewmodel.cpp
    src/viewmodel/investimentiviewmodel.h
    src/viewmodel/modellocategorie.cpp
    src/viewmodel/modellocategorie.h
    src/viewmodel/modellomovimenti.cpp
    src/viewmodel/modellomovimenti.h
    src/viewmodel/modellospese.cpp
    src/viewmodel/modellospese.h
    src/viewmodel/modulomovimentoviewmodel.cpp
    src/viewmodel/modulomovimentoviewmodel.h
    src/viewmodel/novitaviewmodel.cpp
    src/viewmodel/novitaviewmodel.h
    src/viewmodel/preferenze.cpp
    src/viewmodel/preferenze.h
    src/viewmodel/preferenzeviewmodel.cpp
    src/viewmodel/preferenzeviewmodel.h
    src/viewmodel/regolaviewmodel.cpp
    src/viewmodel/regolaviewmodel.h
    src/viewmodel/riconciliazioneviewmodel.cpp
    src/viewmodel/riconciliazioneviewmodel.h
    src/viewmodel/ricorrentiviewmodel.cpp
    src/viewmodel/ricorrentiviewmodel.h
    src/viewmodel/riepilogoviewmodel.cpp
    src/viewmodel/riepilogoviewmodel.h
    src/viewmodel/statisticheviewmodel.cpp
    src/viewmodel/statisticheviewmodel.h
    src/viewmodel/statoviewmodel.cpp
    src/viewmodel/statoviewmodel.h
    src/viewmodel/strumentoviewmodel.cpp
    src/viewmodel/strumentoviewmodel.h
    src/viewmodel/tastierinoimporto.h
)
# src/viewmodel serve al registro dei tipi QML generato, che include gli header per nome semplice.
target_include_directories(bilancio PRIVATE src src/viewmodel)

set_source_files_properties(qml/Stile.qml PROPERTIES QT_QML_SINGLETON_TYPE TRUE)

qt_add_qml_module(bilancio
    URI Bilancio
    VERSION 1.0
    QML_FILES
        qml/DialogoBase.qml
        qml/DialogoData.qml
        qml/DialogoMese.qml
        qml/DialogoSpese.qml
        qml/FinestraErrore.qml
        qml/GraficoAndamento.qml
        qml/Gruppo.qml
        qml/GraficoTorta.qml
        qml/BarraFiltri.qml
        qml/CampoTesto.qml
        qml/Icona.qml
        qml/IconaCategoria.qml
        qml/Tendina.qml
        qml/Main.qml
        qml/PaginaBenzina.qml
        qml/PaginaSalvadanaio.qml
        qml/SceltaIcona.qml
        qml/TavolozzaColori.qml
        qml/PaginaCategorie.qml
        qml/PaginaImpostazioni.qml
        qml/PaginaInvestimenti.qml
        qml/PaginaModulo.qml
        qml/PaginaNovita.qml
        qml/PaginaRegola.qml
        qml/PaginaRiconciliazione.qml
        qml/PaginaRicorrenti.qml
        qml/PaginaRiepilogo.qml
        qml/PaginaMovimenti.qml
        qml/PaginaStatistiche.qml
        qml/PaginaStrumento.qml
        qml/PulsanteIcona.qml
        qml/RiepilogoMese.qml
        qml/RigaMovimento.qml
        qml/SceltaCategoria.qml
        qml/SceltaSegmentata.qml
        qml/SceltaStrumento.qml
        qml/Stile.qml
        qml/Tastierino.qml
    # Novità delle versioni, lette dal NovitaViewModel.
    RESOURCES
        qml/novita.json
)

set_target_properties(bilancio PROPERTIES
    WIN32_EXECUTABLE TRUE
    QT_ANDROID_APP_NAME "Bilancio"
    QT_ANDROID_PACKAGE_NAME "it.personale.bilancio"
    QT_ANDROID_VERSION_NAME "${PROJECT_VERSION}"
    QT_ANDROID_VERSION_CODE ${BILANCIO_CODICE_VERSIONE}
    QT_ANDROID_MIN_SDK_VERSION 28
    QT_ANDROID_TARGET_SDK_VERSION 36
    QT_ANDROID_APP_ICON "@drawable/portafoglio"
    QT_ANDROID_PACKAGE_SOURCE_DIR "${CMAKE_CURRENT_SOURCE_DIR}/android"
)

bilancio_imposta_avvisi(bilancio)
# La versione dell'app viene solo da project(... VERSION ...).
target_compile_definitions(bilancio PRIVATE BILANCIO_VERSIONE="${PROJECT_VERSION}")
if(MSVC)
    # C4702 (codice non eseguibile) nasce negli header di Qt dentro il C++ generato
    # da qmlcachegen per i file QML: non riguarda il codice scritto a mano.
    target_compile_options(bilancio PRIVATE /wd4702)
endif()

# Icona del portafoglio su Windows; su Android la imposta QT_ANDROID_APP_ICON.
if(WIN32)
    target_sources(bilancio PRIVATE src/bilancio.rc)
endif()

target_link_libraries(bilancio PRIVATE
    bilancio_dominio
    bilancio_dati
    bilancio_servizi
    Qt6::Quick
    Qt6::QuickControls2
)

include(GNUInstallDirs)
install(TARGETS bilancio
    BUNDLE DESTINATION .
    LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
)

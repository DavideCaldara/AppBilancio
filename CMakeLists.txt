cmake_minimum_required(VERSION 3.25)

project(Bilancio
    VERSION 0.1.0
    DESCRIPTION "App personale per il bilancio"
    LANGUAGES CXX)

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
    src/dominio/calcolosaldi.cpp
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
        qml/DialogoData.qml
        qml/DialogoSpese.qml
        qml/FinestraErrore.qml
        qml/GraficoAndamento.qml
        qml/GraficoTorta.qml
        qml/BarraFiltri.qml
        qml/Main.qml
        qml/PaginaImpostazioni.qml
        qml/PaginaInvestimenti.qml
        qml/PaginaModulo.qml
        qml/PaginaRegola.qml
        qml/PaginaRiconciliazione.qml
        qml/PaginaRicorrenti.qml
        qml/PaginaRiepilogo.qml
        qml/PaginaMovimenti.qml
        qml/PaginaSegnaposto.qml
        qml/PaginaStatistiche.qml
        qml/PaginaStrumento.qml
        qml/RiepilogoMese.qml
        qml/RigaMovimento.qml
        qml/SceltaStrumento.qml
        qml/Stile.qml
        qml/Tastierino.qml
)

set_target_properties(bilancio PROPERTIES
    WIN32_EXECUTABLE TRUE
    QT_ANDROID_APP_NAME "Bilancio"
    QT_ANDROID_PACKAGE_NAME "it.personale.bilancio"
    QT_ANDROID_VERSION_NAME "${PROJECT_VERSION}"
    QT_ANDROID_VERSION_CODE 1
    QT_ANDROID_MIN_SDK_VERSION 28
    QT_ANDROID_TARGET_SDK_VERSION 36
    QT_ANDROID_APP_ICON "@drawable/portafoglio"
    QT_ANDROID_PACKAGE_SOURCE_DIR "${CMAKE_CURRENT_SOURCE_DIR}/android"
)

bilancio_imposta_avvisi(bilancio)
if(MSVC)
    # C4702 (codice non eseguibile) nasce negli header di Qt dentro il C++ generato
    # da qmlcachegen per i file QML: non riguarda il codice scritto a mano.
    target_compile_options(bilancio PRIVATE /wd4702)
endif()

target_link_libraries(bilancio PRIVATE
    bilancio_dominio
    bilancio_dati
    bilancio_servizi
    Qt6::Quick
    Qt6::QuickControls2
)

# Importatore XLSX per PC: usa il reader OOXML privato di Qt Core solo qui,
# senza aggiungere dipendenze nell'app o nel pacchetto Android.
if(WIN32)
    find_package(Qt6 6.12 REQUIRED COMPONENTS CorePrivate)
    qt_add_executable(bilancio_importatore
        src/importazione/main.cpp
        src/importazione/importatore.cpp
        src/importazione/importatore.h
        src/importazione/lettorexlsx.cpp
        src/importazione/lettorexlsx.h
        src/importazione/mappatura.cpp
        src/importazione/mappatura.h
    )
    target_link_libraries(bilancio_importatore PRIVATE
        bilancio_dati
        bilancio_servizi
        Qt6::Core
        Qt6::CorePrivate
    )
    bilancio_imposta_avvisi(bilancio_importatore)
endif()

include(GNUInstallDirs)
install(TARGETS bilancio
    BUNDLE DESTINATION .
    LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
)

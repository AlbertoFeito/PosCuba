cmake_minimum_required(VERSION 3.16)

project(PosCuba VERSION 1.8.3 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)

option(POS_GUI_ONLY "Compilar como aplicacion GUI sin consola (Windows)" OFF)
option(POS_BUILD_TESTS "Compilar tests unitarios (QtTest)" ON)

# Qt 6 si esta disponible, si no Qt 5 (minimo 5.14).
find_package(QT NAMES Qt6 Qt5 REQUIRED COMPONENTS Core)
set(POS_QT_COMPONENTS Core Gui Qml Quick QuickControls2 Sql PrintSupport)
if(POS_BUILD_TESTS)
    list(APPEND POS_QT_COMPONENTS Test)
endif()
find_package(Qt${QT_VERSION_MAJOR} REQUIRED COMPONENTS ${POS_QT_COMPONENTS})

if(QT_VERSION_MAJOR EQUAL 5 AND Qt5Core_VERSION VERSION_LESS 5.14)
    message(FATAL_ERROR "Se requiere Qt 5.14 o superior (encontrado ${Qt5Core_VERSION})")
endif()
message(STATUS "Compilando con Qt ${QT_VERSION}")

# ---- Nucleo compartido por la app y los tests ----
# OBJECT (no STATIC) para que los recursos .qrc no se pierdan al enlazar.
add_library(poscore OBJECT
    src/core/Money.cpp
    src/core/Money.h
    src/core/Area.h
    src/core/Purchase.h
    src/core/Product.h
    src/core/ProductValidator.cpp
    src/core/ProductValidator.h
    src/core/Currency.h
    src/core/Customer.h
    src/core/Expense.h
    src/core/CsvWriter.cpp
    src/core/CsvWriter.h
    src/core/CsvReader.cpp
    src/core/CsvReader.h
    src/core/HelpCatalog.cpp
    src/core/HelpCatalog.h
    src/core/Report.h
    src/core/Sale.h
    src/core/ScanDetector.cpp
    src/core/ScanDetector.h
    src/core/SaleCalculator.cpp
    src/core/SaleCalculator.h
    src/core/Session.h
    src/core/TicketFormatter.cpp
    src/core/TicketFormatter.h
    src/core/TransfermovilQr.cpp
    src/core/TransfermovilQr.h
    src/core/User.h
    src/core/StockMovement.h
    src/core/services/BackupService.cpp
    src/core/services/BackupService.h
    src/core/services/CashService.cpp
    src/core/services/CashService.h
    src/core/services/CurrencyService.cpp
    src/core/services/CurrencyService.h
    src/core/services/CustomerService.cpp
    src/core/services/CustomerService.h
    src/core/services/ExpenseService.cpp
    src/core/services/ExpenseService.h
    src/core/services/InventoryService.cpp
    src/core/services/InventoryService.h
    src/core/services/MarketService.cpp
    src/core/services/MarketService.h
    src/core/services/OrderService.cpp
    src/core/services/OrderService.h
    src/core/Market.h
    src/core/Supply.h
    src/core/services/SupplyService.cpp
    src/core/services/SupplyService.h
    src/data/repositories/OrderRepository.cpp
    src/data/repositories/OrderRepository.h
    src/core/services/PricingService.cpp
    src/core/services/PricingService.h
    src/core/services/PurchaseService.cpp
    src/core/services/PurchaseService.h
    src/core/services/SupplierService.cpp
    src/core/services/SupplierService.h
    src/core/services/ProductImportService.cpp
    src/core/services/ProductImportService.h
    src/core/services/ProductService.cpp
    src/core/services/ProductService.h
    src/core/services/RefundService.cpp
    src/core/services/RefundService.h
    src/core/services/ReportService.cpp
    src/core/services/ReportService.h
    src/core/services/SaleService.cpp
    src/core/services/SaleService.h
    src/core/services/UserService.cpp
    src/core/services/UserService.h
    src/data/Database.cpp
    src/data/Database.h
    src/data/Migrator.cpp
    src/data/Migrator.h
    src/data/repositories/CashRepository.cpp
    src/data/repositories/CashRepository.h
    src/data/repositories/CategoryRepository.cpp
    src/data/repositories/CategoryRepository.h
    src/data/repositories/CurrencyRepository.cpp
    src/data/repositories/CurrencyRepository.h
    src/data/repositories/CustomerRepository.cpp
    src/data/repositories/CustomerRepository.h
    src/data/repositories/ExpenseRepository.cpp
    src/data/repositories/ExpenseRepository.h
    src/data/repositories/ProductRepository.cpp
    src/data/repositories/ProductRepository.h
    src/data/repositories/PurchaseRepository.cpp
    src/data/repositories/PurchaseRepository.h
    src/data/repositories/SupplierRepository.cpp
    src/data/repositories/SupplierRepository.h
    src/data/Transaction.h
    src/data/repositories/StockMovementRepository.cpp
    src/data/repositories/StockMovementRepository.h
    src/data/repositories/RefundRepository.cpp
    src/data/repositories/RefundRepository.h
    src/data/repositories/SaleRepository.cpp
    src/data/repositories/SaleRepository.h
    src/data/repositories/SettingsRepository.cpp
    src/data/repositories/SettingsRepository.h
    src/data/repositories/UserRepository.cpp
    src/data/repositories/UserRepository.h
    src/models/CartModel.cpp
    src/models/CartModel.h
    src/models/CategoryListModel.cpp
    src/models/CategoryListModel.h
    src/models/MenuModel.cpp
    src/models/MenuModel.h
    src/models/MovementListModel.cpp
    src/models/MovementListModel.h
    src/models/ProductListModel.cpp
    src/models/ProductListModel.h
    sql.qrc
    manual.qrc
)
target_include_directories(poscore PUBLIC src)
target_link_libraries(poscore PUBLIC
    Qt${QT_VERSION_MAJOR}::Core
    Qt${QT_VERSION_MAJOR}::Sql
)

# ---- Codigos QR (third_party/README.md) ----
add_library(posqr STATIC
    third_party/qrcodegen/qrcodegen.cpp
    third_party/qrcodegen/qrcodegen.hpp
    third_party/quirc/decode.c
    third_party/quirc/identify.c
    third_party/quirc/quirc.c
    third_party/quirc/quirc.h
    third_party/quirc/quirc_internal.h
    third_party/quirc/version_db.c
)
target_include_directories(posqr PUBLIC third_party/qrcodegen third_party/quirc)
set_target_properties(posqr PROPERTIES AUTOMOC OFF AUTORCC OFF COMPILE_WARNING_AS_ERROR OFF)

# ---- Aplicacion ----
# Todo lo de la app menos main.cpp, compartido por las dos ediciones (y por tst_market).
add_library(posapp OBJECT
    src/app/AppController.cpp
    src/app/AppController.h
    src/app/Formatter.cpp
    src/app/Formatter.h
    src/controllers/AreaController.cpp
    src/controllers/AreaController.h
    src/controllers/BackupController.cpp
    src/controllers/BackupController.h
    src/controllers/CashController.cpp
    src/controllers/CashController.h
    src/controllers/CatalogController.cpp
    src/controllers/CatalogController.h
    src/controllers/CurrencyController.cpp
    src/controllers/CustomerController.cpp
    src/controllers/CustomerController.h
    src/controllers/ExpenseController.cpp
    src/controllers/ExpenseController.h
    src/controllers/CurrencyController.h
    src/controllers/HelpController.cpp
    src/controllers/HelpController.h
    src/controllers/InventoryController.cpp
    src/controllers/InventoryController.h
    src/controllers/MarketController.cpp
    src/controllers/MarketController.h
    src/controllers/ProductController.cpp
    src/controllers/ProductController.h
    src/controllers/PurchaseController.cpp
    src/controllers/PurchaseController.h
    src/controllers/RefundController.cpp
    src/controllers/RefundController.h
    src/controllers/ReportController.cpp
    src/controllers/ReportController.h
    src/controllers/SaleController.cpp
    src/controllers/SaleController.h
    src/controllers/ScanGuard.cpp
    src/controllers/ScanGuard.h
    src/controllers/SupplyController.cpp
    src/controllers/SupplyController.h
    src/controllers/TicketController.cpp
    src/controllers/TicketController.h
    src/controllers/TransfermovilController.cpp
    src/controllers/TransfermovilController.h
    src/controllers/UserController.cpp
    src/controllers/UserController.h
    src/printing/TicketPrinter.cpp
    src/printing/TicketPrinter.h
    src/qr/QrImageReader.cpp
    src/qr/QrImageReader.h
    src/qr/QrItem.cpp
    src/qr/QrItem.h
    qml.qrc
)
target_link_libraries(posapp PUBLIC
    poscore
    posqr
    Qt${QT_VERSION_MAJOR}::Gui
    Qt${QT_VERSION_MAJOR}::Qml
    Qt${QT_VERSION_MAJOR}::Quick
    Qt${QT_VERSION_MAJOR}::QuickControls2
    Qt${QT_VERSION_MAJOR}::PrintSupport
)

# Un ejecutable por edicion: PosCuba.exe (Tienda) y PosCubaMercado.exe (Mercado).
function(pos_add_edition target exe market icon description)
    add_executable(${target} src/main.cpp)
    set_target_properties(${target} PROPERTIES OUTPUT_NAME ${exe})
    target_compile_definitions(${target} PRIVATE POS_MARKET_EDITION=${market})
    if(POS_GUI_ONLY)
        set_target_properties(${target} PROPERTIES WIN32_EXECUTABLE ON)
    endif()
    if(WIN32)
        # Icono e informacion de version del .exe (barras normales: valen para windres y rc.exe)
        set(POS_EXE_NAME "${exe}")
        set(POS_FILE_DESCRIPTION "${description}")
        set(POS_ICON_PATH "${CMAKE_CURRENT_SOURCE_DIR}/resources/icons/${icon}")
        configure_file(resources/app.rc.in ${CMAKE_CURRENT_BINARY_DIR}/${target}.rc @ONLY)
        target_sources(${target} PRIVATE ${CMAKE_CURRENT_BINARY_DIR}/${target}.rc)
    endif()
    # Las librerias OBJECT se enlazan todas directamente (sus objetos no pasan de una a otra).
    target_link_libraries(${target} PRIVATE posapp poscore posqr)
endfunction()

pos_add_edition(pos PosCuba 0 poscuba.ico "PosCuba - Punto de venta")
pos_add_edition(posmercado PosCubaMercado 1 poscuba-mercado.ico "PosCuba Mercado - Punto de venta")

foreach(t poscore posapp pos posmercado)
    target_compile_definitions(${t} PRIVATE QT_DEPRECATED_WARNINGS POS_VERSION="${PROJECT_VERSION}")
    if(MSVC)
        target_compile_options(${t} PRIVATE /W4 /utf-8)
    else()
        target_compile_options(${t} PRIVATE -Wall -Wextra)
    endif()
endforeach()

# ---- Tests ----
if(POS_BUILD_TESTS)
    enable_testing()
    foreach(name tst_money tst_productservice tst_inventory tst_salecalculator tst_sale tst_ticket tst_reports tst_users tst_backup tst_currency tst_help tst_refund tst_catalog tst_credit tst_expenses)
        add_executable(${name} tests/${name}.cpp)
        target_link_libraries(${name} PRIVATE poscore Qt${QT_VERSION_MAJOR}::Test)
        if(MSVC)
            target_compile_options(${name} PRIVATE /utf-8)
        endif()
        add_test(NAME ${name} COMMAND ${name})
    endforeach()
    # tst_help revisa que los temas de ayuda usados en la interfaz existan en el manual.
    target_compile_definitions(tst_help PRIVATE POS_SOURCE_DIR="${CMAKE_CURRENT_SOURCE_DIR}")

    # Compras: incluye el controlador para comprobar el contrato con QML.
    add_executable(tst_purchases tests/tst_purchases.cpp
        src/controllers/PurchaseController.cpp src/controllers/PurchaseController.h)
    target_link_libraries(tst_purchases PRIVATE poscore Qt${QT_VERSION_MAJOR}::Test)
    if(MSVC)
        target_compile_options(tst_purchases PRIVATE /utf-8)
    endif()
    add_test(NAME tst_purchases COMMAND tst_purchases)

    # Mercado: pedidos, raciones, mermas y controladores.
    add_executable(tst_market tests/tst_market.cpp)
    target_link_libraries(tst_market PRIVATE posapp poscore posqr Qt${QT_VERSION_MAJOR}::Test)
    if(MSVC)
        target_compile_options(tst_market PRIVATE /utf-8)
    endif()
    add_test(NAME tst_market COMMAND tst_market)
    set_tests_properties(tst_market PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen")

    # Insumos de elaboracion (separados de lo que se vende).
    add_executable(tst_supplies tests/tst_supplies.cpp)
    target_link_libraries(tst_supplies PRIVATE posapp poscore posqr Qt${QT_VERSION_MAJOR}::Test)
    if(MSVC)
        target_compile_options(tst_supplies PRIVATE /utf-8)
    endif()
    add_test(NAME tst_supplies COMMAND tst_supplies)
    set_tests_properties(tst_supplies PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen")

    # Areas Mercado y Cafeteria.
    add_executable(tst_areas tests/tst_areas.cpp)
    target_link_libraries(tst_areas PRIVATE posapp poscore posqr Qt${QT_VERSION_MAJOR}::Test)
    if(MSVC)
        target_compile_options(tst_areas PRIVATE /utf-8)
    endif()
    add_test(NAME tst_areas COMMAND tst_areas)
    set_tests_properties(tst_areas PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen")

    # Lector de barras: deteccion y campos protegidos, con la ventana de compra real.
    add_executable(tst_scanguard tests/tst_scanguard.cpp)
    target_link_libraries(tst_scanguard PRIVATE posapp poscore posqr Qt${QT_VERSION_MAJOR}::Test)
    if(MSVC)
        target_compile_options(tst_scanguard PRIVATE /utf-8)
    endif()
    add_test(NAME tst_scanguard COMMAND tst_scanguard)
    set_tests_properties(tst_scanguard PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen")

    # Una semana de operaciones al azar: existencias, caja, deudas y ganancias contra cuentas aparte.
    add_executable(tst_week tests/tst_week.cpp)
    target_link_libraries(tst_week PRIVATE poscore Qt${QT_VERSION_MAJOR}::Test)
    if(MSVC)
        target_compile_options(tst_week PRIVATE /utf-8)
    endif()
    add_test(NAME tst_week COMMAND tst_week)

    # Impresion: necesita GUI (fuentes), se ejecuta con la plataforma offscreen.
    add_executable(tst_ticketprinter tests/tst_ticketprinter.cpp src/printing/TicketPrinter.cpp)
    target_link_libraries(tst_ticketprinter PRIVATE poscore Qt${QT_VERSION_MAJOR}::Test
        Qt${QT_VERSION_MAJOR}::Gui Qt${QT_VERSION_MAJOR}::PrintSupport)
    add_test(NAME tst_ticketprinter COMMAND tst_ticketprinter)
    set_tests_properties(tst_ticketprinter PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen")

    # QR de Transfermovil: contenido, dibujo y lectura de imagenes, con el controlador.
    add_executable(tst_transfermovil tests/tst_transfermovil.cpp
        src/controllers/TransfermovilController.cpp src/controllers/TransfermovilController.h
        src/qr/QrImageReader.cpp src/qr/QrItem.cpp src/qr/QrItem.h)
    target_link_libraries(tst_transfermovil PRIVATE poscore posqr Qt${QT_VERSION_MAJOR}::Test
        Qt${QT_VERSION_MAJOR}::Gui Qt${QT_VERSION_MAJOR}::Quick)
    if(MSVC)
        target_compile_options(tst_transfermovil PRIVATE /utf-8)
    endif()
    add_test(NAME tst_transfermovil COMMAND tst_transfermovil)
    set_tests_properties(tst_transfermovil PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen")
endif()

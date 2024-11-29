cmake_minimum_required(VERSION 3.16)

project(CTS VERSION 0.1 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(Qt6 REQUIRED COMPONENTS Quick WebSockets Network)
find_package(ZLIB REQUIRED)

qt_standard_project_setup()

add_subdirectory(Log)
add_subdirectory(ta-lib)

qt_add_executable(ctsServer
    mainserver.cpp
)

qt_add_qml_module(ctsServer
    URI ctsServer_qml
    VERSION 1.0
    # QML_FILES
    SOURCES bingx.h bingx.cpp
    SOURCES BrokerType.h
    SOURCES MarketType.h
    SOURCES BrokerEnvironment.h
    SOURCES RateLimit.h
    SOURCES HTTPRequestType.h
    SOURCES BrokerAPIRequestSecurityType.h
    SOURCES BrokerAccountCredentials.h
    SOURCES BrokerEndpoint.h
    SOURCES requestmanager.cpp requestmanager.h
    SOURCES Currency.h TradingPair.h
    SOURCES OrderSide.h
    SOURCES MarketStatus.h
    SOURCES qcompressor.cpp qcompressor.h
    SOURCES BingXSpotOrderType.h
    SOURCES BingXSpotOrderUpdateReport.h
    SOURCES IBroker.h
    SOURCES BingXSpotOrderStatus.h
    SOURCES Timeframe.h
    SOURCES CandleID.h
    SOURCES CandleData.h
    SOURCES NewTradeReport.h
    SOURCES manager.h manager.cpp
    SOURCES wavestrategy.h wavestrategy.cpp
    SOURCES ITradeModule.h
    SOURCES strategymodulebase.h strategymodulebase.cpp
    SOURCES ReliableDouble.h
    SOURCES MarketEvaluation.h
    SOURCES strategyplug.h strategyplug.cpp
    SOURCES UserAccountCredentials.h
    SOURCES useraccount.h useraccount.cpp
    SOURCES StrategyType.h
    SOURCES strategyrouter.h strategyrouter.cpp
    SOURCES marketselector.h marketselector.cpp
    SOURCES brokeraccountmanager.h brokeraccountmanager.cpp
    SOURCES spotbalancemanager.h spotbalancemanager.cpp
    SOURCES Balance.h
    SOURCES CurrencyAmount.h
    SOURCES spotmarketmanager.h spotmarketmanager.cpp
    SOURCES BalanceLimitType.h
    SOURCES weightedaveragepricetracker.h weightedaveragepricetracker.cpp
    SOURCES CurrencyBalanceStatus.h
    SOURCES bingxordermanager.h bingxordermanager.cpp
    SOURCES ordermanagerbase.h ordermanagerbase.cpp
    SOURCES bingxspotorder.h bingxspotorder.cpp
    SOURCES BingXTimeInForce.h
    SOURCES pricetracker.h pricetracker.cpp
    SOURCES IPriceModule.h
    SOURCES profitplan.h profitplan.cpp
    SOURCES channelstrategy.h channelstrategy.cpp
    SOURCES PriceTick.h
    SOURCES ICandleModule.h
    SOURCES channelobserver.h channelobserver.cpp
    SOURCES ctstester.h ctstester.cpp
    SOURCES supportresistlevelv2.h supportresistlevelv2.cpp
    SOURCES pivotobserver.h pivotobserver.cpp
    SOURCES CandlePricePointCalculationMethod.h
    SOURCES candleholder.h candleholder.cpp
    SOURCES planexecutiondetails.h planexecutiondetails.cpp
    SOURCES strategyprofiler.h strategyprofiler.cpp
)

qt_add_executable(ctsClient
    mainclient.cpp
)

qt_add_qml_module(ctsClient
    URI ctsClient_qml
    VERSION 1.0
    QML_FILES Main.qml
    SOURCES bingx.h bingx.cpp
    SOURCES BrokerType.h
    SOURCES MarketType.h
    SOURCES BrokerEnvironment.h
    SOURCES RateLimit.h
    SOURCES HTTPRequestType.h
    SOURCES BrokerAPIRequestSecurityType.h
    SOURCES BrokerAccountCredentials.h
    SOURCES BrokerEndpoint.h
    SOURCES requestmanager.cpp requestmanager.h
    SOURCES Currency.h TradingPair.h
    SOURCES OrderSide.h
    SOURCES MarketStatus.h
    SOURCES qcompressor.cpp qcompressor.h
    SOURCES BingXSpotOrderType.h
    SOURCES BingXSpotOrderUpdateReport.h
    SOURCES IBroker.h
    SOURCES BingXSpotOrderStatus.h
    SOURCES Timeframe.h
    SOURCES CandleID.h
    SOURCES CandleData.h
    SOURCES NewTradeReport.h
    SOURCES manager.h manager.cpp
    SOURCES wavestrategy.h wavestrategy.cpp
    SOURCES ITradeModule.h
    SOURCES strategymodulebase.h strategymodulebase.cpp
    SOURCES ReliableDouble.h
    SOURCES MarketEvaluation.h
    SOURCES strategyplug.h strategyplug.cpp
    SOURCES UserAccountCredentials.h
    SOURCES useraccount.h useraccount.cpp
    SOURCES StrategyType.h
    SOURCES strategyrouter.h strategyrouter.cpp
    SOURCES marketselector.h marketselector.cpp
    SOURCES brokeraccountmanager.h brokeraccountmanager.cpp
    SOURCES spotbalancemanager.h spotbalancemanager.cpp
    SOURCES Balance.h
    SOURCES CurrencyAmount.h
    SOURCES spotmarketmanager.h spotmarketmanager.cpp
    SOURCES BalanceLimitType.h
    SOURCES weightedaveragepricetracker.h weightedaveragepricetracker.cpp
    SOURCES CurrencyBalanceStatus.h
    SOURCES bingxordermanager.h bingxordermanager.cpp
    SOURCES ordermanagerbase.h ordermanagerbase.cpp
    SOURCES bingxspotorder.h bingxspotorder.cpp
    SOURCES BingXTimeInForce.h
    SOURCES pricetracker.h pricetracker.cpp
    SOURCES IPriceModule.h
    SOURCES profitplan.h profitplan.cpp
    SOURCES channelstrategy.h channelstrategy.cpp
    SOURCES PriceTick.h
    SOURCES ICandleModule.h
    SOURCES channelobserver.h channelobserver.cpp
    SOURCES ctstester.h ctstester.cpp
    SOURCES supportresistlevelv2.h supportresistlevelv2.cpp
    SOURCES pivotobserver.h pivotobserver.cpp
    SOURCES CandlePricePointCalculationMethod.h
    SOURCES candleholder.h candleholder.cpp
    SOURCES strategytester.h strategytester.cpp
    SOURCES planexecutiondetails.h planexecutiondetails.cpp
    SOURCES ICandleHistoryDigest.h
    SOURCES guicandledata.h guicandledata.cpp
    QML_FILES QMLStrategyTester.qml
    SOURCES strategyprofiler.h strategyprofiler.cpp
    SOURCES candleobserver.h candleobserver.cpp
    SOURCES ICandleObserverModule.h
    SOURCES fvgcandleobservermodule.h fvgcandleobservermodule.cpp
    SOURCES fvgstrategy.h fvgstrategy.cpp
    SOURCES candlestickamodulemanager.h candlestickamodulemanager.cpp
    SOURCES ICandleStickaModule.h
    SOURCES hammercandlestickamodule.h hammercandlestickamodule.cpp
    SOURCES morningstarcandlestickamodule.h morningstarcandlestickamodule.cpp
    SOURCES marubozucandlestickamodule.h marubozucandlestickamodule.cpp
    SOURCES morningstardojicandlestickamodule.h morningstardojicandlestickamodule.cpp
    SOURCES haramicandlestickamodule.h haramicandlestickamodule.cpp
    SOURCES haramicrosscandlestickamodule.h haramicrosscandlestickamodule.cpp
    SOURCES engulfingcandlestickamodule.h engulfingcandlestickamodule.cpp
    SOURCES bodyconfirmationcandlestickamodule.h bodyconfirmationcandlestickamodule.cpp
)

# Qt for iOS sets MACOSX_BUNDLE_GUI_IDENTIFIER automatically since Qt 6.1.
# If you are developing for iOS or macOS you should consider setting an
# explicit, fixed bundle identifier manually though.
set_target_properties(ctsServer PROPERTIES
#    MACOSX_BUNDLE_GUI_IDENTIFIER com.example.ctsServer
    MACOSX_BUNDLE_BUNDLE_VERSION ${PROJECT_VERSION}
    MACOSX_BUNDLE_SHORT_VERSION_STRING ${PROJECT_VERSION_MAJOR}.${PROJECT_VERSION_MINOR}
    MACOSX_BUNDLE TRUE
    WIN32_EXECUTABLE TRUE
)
set_target_properties(ctsClient PROPERTIES
#    MACOSX_BUNDLE_GUI_IDENTIFIER com.example.ctsClient
    MACOSX_BUNDLE_BUNDLE_VERSION ${PROJECT_VERSION}
    MACOSX_BUNDLE_SHORT_VERSION_STRING ${PROJECT_VERSION_MAJOR}.${PROJECT_VERSION_MINOR}
    MACOSX_BUNDLE TRUE
    WIN32_EXECUTABLE TRUE
)

target_link_libraries(ctsServer
    PRIVATE Qt::Quick
    PRIVATE Qt::Network
    PRIVATE Qt::WebSockets
    PRIVATE Log
    PRIVATE ZLIB::ZLIB
    PRIVATE TA-Lib
)
target_link_libraries(ctsClient
    PRIVATE Qt::Quick
    PRIVATE Qt::Network
    PRIVATE Qt::WebSockets
    PRIVATE Log
    PRIVATE ZLIB::ZLIB
    PRIVATE TA-Lib
)

include(GNUInstallDirs)
install(TARGETS ctsServer
    BUNDLE DESTINATION .
    LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
)
install(TARGETS ctsClient
    BUNDLE DESTINATION .
    LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
)

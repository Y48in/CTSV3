import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

import ctsClient_qml 1.0

Item {
    ColumnLayout {
        RowLayout {
            spacing: 40
            RowLayout {
                Label {
                    text: "Exchange"
                }
                ComboBox {
                    id: brokerSelectComboBox
                    model: BrokerType.getComboBoxModel()
                    textRole: "text"
                    valueRole: "value"
                    onAccepted: {
                        StrategyTester.broker = currentValue
                    }
                    Component.onCompleted: {
                        accepted()
                    }
                }
            }
            RowLayout {
                Label {
                    text: "Fee Per Trade"
                }
                TextField {
                    text: "0.001"
                    onEditingFinished: {
                        StrategyTester.exchangeFeePercentPerTrade = text
                    }
                    Component.onCompleted: {
                        accepted()
                    }
                }
            }

            RowLayout {
                Label {
                    text: "Environment"
                }
                ComboBox {
                    id: environmentSelectComboBox
                    model: BrokerEnvironment.getComboBoxModel()
                    textRole: "text"
                    valueRole: "value"
                    onAccepted: {
                        StrategyTester.environment = currentValue
                    }
                    Component.onCompleted: {
                        accepted()
                    }
                }
            }
            RowLayout {
                Label {
                    text: "Market"
                }
                ComboBox {
                    id: marketSelectComboBox
                    model: MarketType.getComboBoxModel()
                    textRole: "text"
                    valueRole: "value"
                    onAccepted: {
                        StrategyTester.market = currentValue
                    }
                    Component.onCompleted: {
                        accepted()
                    }
                }
            }
        }

        RowLayout {
            spacing: 100
            RowLayout {
                spacing: 40
                Label {
                    text: "Pair"
                }
                RowLayout {
                    RowLayout {
                        Label {
                            text: "Base"
                        }
                        TextField {
                            id: pairBaseTF
                            text: "BTC"
                            onEditingFinished: {
                                if(pairQuoteTF.length == 0)
                                    return
                                var newPair = ({})
                                newPair["base"] = text
                                newPair["quote"] = pairQuoteTF.text
                                StrategyTester.pair = newPair
                            }
                            Component.onCompleted: {
                                editingFinished()
                            }
                        }
                    }
                    RowLayout {
                        Label {
                            text: "Quote"
                        }
                        TextField {
                            id: pairQuoteTF
                            text: "USDT"
                            onEditingFinished: {
                                if(pairBaseTF.length == 0)
                                    return
                                var newPair = ({})
                                newPair["base"] = pairBaseTF.text
                                newPair["quote"] = text
                                StrategyTester.pair = newPair
                            }
                            Component.onCompleted: {
                                editingFinished()
                            }
                        }
                    }
                }
            }

            RowLayout {
                Label {
                    text: "Strategy"
                }
                ComboBox {
                    id: strategySelectComboBox
                    model: StrategyType.getComboBoxModel()
                    textRole: "text"
                    valueRole: "value"
                    onAccepted: {
                        StrategyTester.strategy = currentValue
                    }
                    Component.onCompleted: {
                        currentIndex = 2
                        accepted()
                    }
                }
            }
        }
        RowLayout {
            spacing: 100
            TextMetrics {
                id: dateTimeMetric
                text: "2024-12-30T23:59:59    "
            }

            RowLayout {
                Label {
                    text: "Earliest Time"
                }
                TextField {
                    Layout.minimumWidth: dateTimeMetric.width
                    text: "2024-08-01T00:00:00"
                    onEditingFinished: {
                        let parsedDate = new Date(text) // ISO 8601 format
                        StrategyTester.simulationEarliestTime = parsedDate
                    }
                    Component.onCompleted: {
                        editingFinished()
                    }
                }
            }
            RowLayout {
                Label {
                    text: "End Time"
                }
                TextField {
                    Layout.minimumWidth: dateTimeMetric.width
                    text: "2024-11-21T00:00:00"
                    onEditingFinished: {
                        let parsedDate = new Date(text) // ISO 8601 format
                        StrategyTester.simulationEndTime = parsedDate
                    }
                    Component.onCompleted: {
                        editingFinished()
                    }
                }
            }
            RowLayout {
                Label {
                    text: "Start Time"
                }
                TextField {
                    id: startTimeTF
                    Layout.minimumWidth: dateTimeMetric.width
                    text: "2024-10-05T00:00:00"
                    onEditingFinished: {
                        let parsedDate = new Date(text) // ISO 8601 format
                        StrategyTester.simulationStartTime = parsedDate
                    }
                    Component.onCompleted: {
                        editingFinished()
                    }
                }
            }
            RowLayout {
                Label {
                    text: "Next Stop Time"
                }
                TextField {
                    id: nextStopTimeTF
                    Layout.minimumWidth: dateTimeMetric.width
                    text: "2024-10-05T00:00:00"
                    onEditingFinished: {
                        let parsedDate = new Date(text) // ISO 8601 format
                        StrategyTester.simulationNextStopTime = parsedDate
                    }
                }
            }
        }

        RowLayout {
            Button {
                text: "Start Banking Candles"
                onClicked: {
                    StrategyTester.startBankingCandles()
                    bankingCompleteCheckBox.checkState = Qt.PartiallyChecked
                }
            }
            Button {
                text: "Stop"
                onClicked: {
                    StrategyTester.stopBankingCandles()
                }
            }

            CheckBox {
                id: bankingCompleteCheckBox
                enabled: false
                text: "Banking Completed"
                checkState: Qt.Unchecked
            }
            Connections {
                target: StrategyTester
                function onBankingCandlesFinished() {
                    bankingCompleteCheckBox.checkState = Qt.Checked
                }
            }
        }

        CheckBox {
            id: strategyInitializedCheckBox
            text: "Strategy Initialized"
            enabled: false
            checkState: StrategyTester.strategyInitialized ? Qt.Checked : Qt.Unchecked
        }

        RowLayout {
            // enabled: bankingCompleteCheckBox.checkState == Qt.Checked
            Button {
                text: "Start Simulation"
                onClicked: {
                    StrategyTester.startSimulation()
                    nextStopTimeTF.text = startTimeTF.text
                }
            }
            Button {
                text: "Run To Next Stop"
                onClicked: {
                    StrategyTester.runToNextStop()
                }
            }
            Button {
                text: "Advance By One Small Candle"
                onClicked: {
                    StrategyTester.advanceByOneSmallestCandle()
                }
            }
        }

        RowLayout {
            Label {
                text: "Current simulation Time"
            }

            Label {
                text: StrategyTester.currentSimulationTime
            }
        }

        RowLayout {
            Label {
                text: "Current Wallet Free Quote Quantity"
            }
            Label {
                text: parseFloat(StrategyTester.currentWalletFreeQuoteQuantity)
            }
        }
    }
}

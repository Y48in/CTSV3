# CTS (CTSV3)

CTS is a C++20 cryptocurrency trading and strategy-research application built with Qt 6. The codebase combines exchange connectivity, market-data collection, technical-analysis modules, strategy execution, spot-trading infrastructure, and a historical strategy-testing interface.

The project is organized around a broker abstraction and reusable strategy modules. It contains integrations for BingX and CoinEx, several market-analysis strategies, and a Qt Quick/QML client for configuring and running historical simulations.

> **Project status and scope:** This README describes capabilities visible in the supplied source archive. It does not imply that every feature is production-ready, that live trading has been validated, or that the supplied archive builds without additional dependencies.

## Main capabilities

### Exchange connectivity

The `IBroker` interface defines a common broker contract for market data and account operations. The archive contains implementations for:

- **BingX** — REST and WebSocket communication, public trade/candle subscriptions, private account streams, balance retrieval, pair information, and spot-order support.
- **CoinEx** — REST and WebSocket communication, market-data subscriptions, private account streams, balance retrieval, pair information, and spot-order support.

The code also includes request management, endpoint/environment definitions, rate-limit handling, broker-account credentials, order types/status structures, and exchange-specific order managers.

### Trading strategies

The strategy types declared in the project include:

- **Wave** — trade/price-tick driven strategy logic.
- **Channel** — candle- and trade-driven channel analysis.
- **SupportResistLevelV2** — support/resistance-oriented strategy.
- **FVG** — Fair Value Gap strategy using candle observations and trade updates.

Strategies are built on shared strategy-module infrastructure and can publish `ProfitPlan` objects. `StrategyRouter` tracks strategy initialization/subscription state and groups active plans by market status and profitability index. The current router implementation contains comments indicating that more advanced routing is not yet enabled.

### Technical-analysis modules

The source includes candle observers and candlestick-pattern modules for:

- Hammer
- Morning Star
- Morning Star Doji
- Marubozu
- Harami
- Harami Cross
- Engulfing
- Body confirmation

Additional analysis components include EMA and Fair Value Gap candle observers, a box-moving-minimum observer, pivot observation, support/resistance analysis, candle storage/management, and weighted-average price tracking.

The project also links TA-Lib and initializes it in the client entry point.

### Trading and portfolio infrastructure

Supporting components cover:

- Spot balances and balance limits
- Broker and user account management
- Spot order management
- Price tracking and weighted-average price tracking
- Profit plans with invest/pull-out signals
- Market and trading-pair metadata
- Currency amounts, exchange fees, and order-related data structures

### Historical strategy testing

`StrategyTester` provides a simulation workflow that:

1. Selects a broker, environment, market, trading pair, strategy, and simulation time range.
2. Requests and banks historical candle data for the required timeframes.
3. Advances the simulation through candle data.
4. Executes the selected strategy against the simulated market progression.
5. Uses the strategy profiler and plan-execution details to report simulation results.

The QML testing screen exposes controls for the exchange, fee, environment, market, pair, strategy, and simulation controls. The exact available controls and behavior are defined by `QMLStrategyTester.qml` and `StrategyTester`.

## Architecture at a glance

| Area | Important files |
| --- | --- |
| Application/build definition | `CMakeLists.txt`, `mainclient.cpp`, `mainserver.cpp`, `Dockerfile` |
| Broker abstraction | `IBroker.h` |
| Exchange adapters | `bingx.h/.cpp`, `coinex.h/.cpp` |
| Exchange order handling | `bingxordermanager.*`, `coinexordermanager.*`, `ordermanagerbase.*` |
| Accounts and balances | `manager.*`, `useraccount.*`, `brokeraccountmanager.*`, `spotbalancemanager.*` |
| Strategy infrastructure | `strategymodulebase.*`, `strategyplug.*`, `strategyrouter.*`, `StrategyType.h` |
| Strategies | `wavestrategy.*`, `channelstrategy.*`, `supportresistlevelv2.*`, `fvgstrategy.*` |
| Candle/technical analysis | `candleholder.*`, `candleobserver.*`, `candlestickamodulemanager.*`, `*candlestickamodule.*`, `*observermodule.*` |
| Profit and price tracking | `profitplan.*`, `pricetracker.*`, `weightedaveragepricetracker.*` |
| Backtesting | `strategytester.*`, `strategyprofiler.*`, `planexecutiondetails.*`, `QMLStrategyTester.qml` |
| User interface | `Main.qml`, `QMLStrategyTester.qml` |

## Technology stack

- C++20
- Qt 6 (Quick, Network, WebSockets, QML)
- CMake 3.16 or newer
- ZLIB
- TA-Lib (included as a CMake subdirectory in the build configuration)
- Docker (optional container build)

## Build requirements

The CMake configuration requests:

- A C++20-capable compiler and CMake
- Qt 6 components: `Quick`, `WebSockets`, and `Network`
- ZLIB development files

### Configure and build

Once the required Qt 6/ZLIB development packages are installed:

```bash
cmake -S . -B build
cmake --build build --parallel
```

The CMake project defines two executables:

- `ctsClient` — Qt Quick/QML client.
- `ctsServer` — server executable.

Run the desired executable from the build directory, for example:

```bash
./build/ctsClient
# or
./build/ctsServer
```

The exact runtime requirements depend on the Qt installation, QML modules and exchange configuration.

## Docker

A `Dockerfile` is included. It uses Ubuntu Oracular, installs build tools and Qt-related development packages, configures/builds the project, and sets `/app/build/ctsServer` as the container command.

## Configuration and credentials

Exchange integrations use broker account credential structures and support account-specific private streams and balance operations. **Do not commit real API keys, secrets, or account credentials.** Use exchange API keys with the minimum permissions required, and avoid enabling withdrawal permissions for trading applications.

The supplied client entry-point source contains example/demo account setup and an empty broker-credential initializer. Configure credentials through a secure mechanism before attempting authenticated exchange operations. The current source should be reviewed before running against a live account.

## Safety notice

This software interacts with cryptocurrency markets and includes code paths for spot-order placement. Trading can result in substantial or total loss. Historical simulations do not guarantee future results and may not accurately model fees, slippage, latency, liquidity, exchange outages, or execution failures.

Use testnet/paper environments first where supported. Verify order sizing, balance limits, API permissions, error handling, and risk controls independently. Do not run unattended live trading until the implementation has been audited and thoroughly tested.

## License

This project is distributed under the MIT License. See the [`LICENSE`](LICENSE) file.

The MIT License applies to this project’s own code. Third-party components and dependencies (including Qt, ZLIB, and TA-Lib) remain subject to their respective licenses and terms.

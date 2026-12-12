# SkyBag — Airport Baggage Handling Simulator

A modern C++17 airport baggage handling simulator with an **interactive animated Web App GUI (`SkyBagWebServer.exe`)** and a **console application (`SkyBagCLI.exe`)**, built around five classic object-oriented design patterns.

## Architecture & Design Patterns

| Pattern | Files | Problem Solved |
|---|---|---|
| **Factory** | `src/core/BagFactory.h/.cpp` | Instantiates `StandardBag`, `OversizeBag`, or `FragileBag` behind `IBag` without coupling check-in logic to concrete types. Supports runtime registration of new bag types. |
| **Strategy** | `src/core/RoutingStrategy.h/.cpp` | Swaps routing algorithms (`FastestRouteStrategy`, `TransferPriorityRouteStrategy`) at runtime without conditional branching. |
| **Decorator** | `src/core/BagDecorator.h/.cpp` | Dynamically stacks handling tags (`Priority`, `Fragile`, `HoldForInspection`) in any combination at runtime without combinatorial subclass explosion. |
| **Observer** | `src/core/Observer.h/.cpp` | Subscribes passengers (`PassengerObserver`) and UI/custom channels (`CallbackObserver`) to receive live notifications at every checkpoint. |
| **Singleton** | `src/core/BaggageControlSystem.h/.cpp` | Provides a single source of truth managing all bags, routing strategy, checkpoint progression, hold clearance, and final journey reports. |

## Build Instructions (Windows / Visual Studio 2022)

```powershell
cmake -S . -B build -G "Visual Studio 17 2022" -A x64
cmake --build build --config Release
```

## Running

- **Web App GUI (Real Airport Conveyor & Handler Simulator)**:
  Run `.\build\Release\SkyBagWebServer.exe` and open http://localhost:8080
- **Console Simulator (Interactive)**: `.\build\Release\SkyBagCLI.exe`
- **Console Simulator (Automated Demo)**: `.\build\Release\SkyBagCLI.exe --demo`

# Team Unlox Submission: FreeRTOS Multi-Task Demo

- **Deadline:** December 27, 2026
- **Target:** ESP32 (Arduino Framework / Wokwi Simulation)
- **GitHub Repository:** https://github.com/<akashgothe2007-star>/freertos-multitask-demo
- **Wokwi Share Link:** <ADD_WOKWI_URL>

## Architecture
Three periodic FreeRTOS tasks (`FastLED` at 250 ms, `SlowLED` at 1000 ms, and `Logger` at 2000 ms) use `vTaskDelayUntil` to prevent cumulative drift. Shared telemetry (`gState`) and UART output (`Serial`) are guarded by FreeRTOS mutexes (`gStateMutex`, `gSerialMutex`).

## Concurrency Proof
In the Wokwi run (`POWERON_RESET`), `FreeHeap` stayed constant at `327012` bytes across 90+ seconds with zero resets. Every 2000 ms log interval, `FAST` incremented by 8 toggles and `SLOW` incremented by 2 toggles (`1 -> 9 -> 17` and `1 -> 3 -> 5`).

## Reflection
Using `vTaskDelayUntil` and mutex-protected snapshots keeps timing deterministic and prevents interleaved Serial prints without blocking the scheduler. On physical ESP32 boards, `GPIO 2` shares an onboard LED strap, so swapping to `GPIO 5` or `GPIO 18` is a safe fallback if external loading ever affects boot.

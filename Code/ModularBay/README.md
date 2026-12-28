# Code/ModularBay

Real-time safe C++20 boundary bus and modular expansion bay host for ABDSynths instruments.

## Public API

- `ModularBayBus.h`: Fixed RT-safe audio/CV/gate boundary bus (`BoundaryIn`, `BoundaryOut`, `ModularBayHost`).
- `AbdmModularBayBackend.h`: Direct adapter over `ABDAXModular_Core` `GraphEngine`.
- `ModularBay.cmake`: CMake interface target `ABDShared::ModularBay`.

## Dependencies

- `ABDShared::DspCore`
- C++20 standard library (no heap allocations in audio thread).

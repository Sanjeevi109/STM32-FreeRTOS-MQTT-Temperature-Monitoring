# Final firmware unit tests

This is a separate host-only Unity project alongside the original `TemperatureTests` Ceedling suite. The test code uses hand-written fakes (not generated CMock mocks) to test original firmware logic. All 40 tests passed with GCC and the recovered Unity 2.7.2 sources. No changes to the real firmware were required. See `../../docs/Testing.md` for evidence limitations.

## Execute
```sh
python run_host_tests.py
```
Requires Python 3 and GCC in PATH. The runner creates a temporary executable and cleans it up. The provided Ceedling configuration is intended for the existing Ceedling 1.2.2 environment; optional `ceedling test:all` has not been verified in this packaging environment. If the local Ceedling auto-discovery differs, use the standalone runner, which was actually executed.

## Structure
- `snapshot/` — exact recovered MQTT source and extracted original function bodies.
- `src/` — host wrappers and mock interfaces; never compile into target firmware.
- `test/` — Unity cases and dependency fakes. The fake scheduler exits task loops after a single iteration.
- `vendor/unity/` — Unity files recovered from the user's existing test project build vendor directory; MIT license.

When production source changes, refresh the snapshots and rerun the suite. The SHA256 manifest lists the source files used for this version. The old `TemperatureTests` suite is preserved separately and was not rerun.

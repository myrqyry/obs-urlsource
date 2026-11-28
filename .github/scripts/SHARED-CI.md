# Shared CI qualification

Additive Linux OBS32.2.0/33.0.3 caller pinned to obs-plugin-ci 238f06a.
Retains native Qt and frontend functionality and existing platform
package workflow. Requires actual libcurl loopback HTTP/TLS policy
checks, worker state and snapshot regressions. These are not full
OBS GUI / WebSocket worker acceptance; the existing isolated
run-worker-native-test.sh and run-snapshot-native-test.sh remain.
Local installed OBS32.2.0 build, all three test gates and three-file
module/locale/license archive verified. Hosted native SDK qualification
pending; verified binary test artifacts are enabled, without automatic releases.

Full matrix extension: pin e9eb704 now selects all eight OBS32/33
native package targets. Linux retains the complete existing test gate.
Windows/macOS use the pinned native SDK with the existing full plugin
features and actual staged module/data/license verification.
The six native layout fixtures pass locally; hosted build and actual
native module load are separate qualifications. Binary uploads enabled.

Shared CI preflight pilot: pin 8e15482 initializes pinned submodules in
planning and build jobs, verifies the per-platform same-run engine, and
opts into exact-fingerprint Linux SDK caching. The caller still owns the
three Linux regression gates and platform-specific payload checks.
Windows staging follows the actual template install path
obs-plugins/64bit (not bin/64bit); the latter is the legacy package output.
The standalone tests include the vendored JSON header path explicitly.
The vendored JSON header has four whitespace-only literal-operator
spelling corrections for newer Clang; warnings remain errors.

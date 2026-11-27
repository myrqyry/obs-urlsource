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

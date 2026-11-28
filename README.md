# URL/API Source - Connect Anything to OBS

<div align="center">

[![GitHub](https://img.shields.io/github/license/locaal-ai/obs-urlsource)](https://github.com/locaal-ai/obs-urlsource/blob/main/LICENSE)
[![GitHub Workflow Status](https://img.shields.io/github/actions/workflow/status/locaal-ai/obs-urlsource/push.yaml)](https://github.com/locaal-ai/obs-urlsource/actions/workflows/push.yaml)
[![Total downloads](https://img.shields.io/github/downloads/locaal-ai/obs-urlsource/total)](https://github.com/locaal-ai/obs-urlsource/releases)
[![GitHub release (latest by date)](https://img.shields.io/github/v/release/locaal-ai/obs-urlsource)](https://github.com/locaal-ai/obs-urlsource/releases)

</div>

<div align="center">
Download</br>
<a href="https://github.com/locaal-ai/obs-urlsource/releases/download/0.4.0/obs-urlsource-0.4.0-windows-x64.zip"><img src="https://img.shields.io/badge/Windows-0078D6?style=for-the-badge" /></a>
<a href="https://github.com/locaal-ai/obs-urlsource/releases/download/0.4.0/obs-urlsource-0.4.0-macos-universal.pkg"><img src="https://img.shields.io/badge/Mac-000000?style=for-the-badge&logo=Apple" /></a>
<a href="https://github.com/locaal-ai/obs-urlsource/releases/download/0.4.0/obs-urlsource-0.4.0-source.tar.xz"><img src="https://img.shields.io/badge/Linux-FCC624?style=for-the-badge&logo=linux&logoColor=black"/></a>
</div>

## Introduction

The URL/API Source is a plugin for [OBS Studio](https://obsproject.com) that allows fetcing data from a URL, API endpoint or file and displays it as text, image or even audio. 

### Usage Tutorials
Watch quick tutorials on how to use and setup the URL/API source on your OBS scene.
<div align="center">
  <a href="https://youtu.be/E_UMNIfgR5w" target="_blank">
    <img width="27%" src="https://github-production-user-asset-6210df.s3.amazonaws.com/441170/258666347-327a632f-62f3-4365-af8e-6bb91f5a56ef.jpeg" />
  </a>
  <a href="https://youtu.be/hwHgNcPJEfM" target="_blank">
    <img width="27%" src="https://github-production-user-asset-6210df.s3.amazonaws.com/441170/271332973-a482c56a-6c21-494b-b8a4-95216210ab58.jpeg" />
  </a>
  <a href="https://youtu.be/kgAOCijJ51Q" target="_blank">
    <img width="27%" src="https://github-production-user-asset-6210df.s3.amazonaws.com/441170/280917569-fba369e7-b91f-4e76-90ff-09e8cbb75ffc.jpeg" />
  </a>
</div>

Additional things to do with URL/API source to upgrade your content:

- [HTML live website Scraping (18 min)](https://youtu.be/kgAOCijJ51Q)
- [Use ChatGPT](https://youtu.be/4BTmoKr0YMw)
- [Live Narration of your content with GPT](https://youtu.be/2wJ72DcgBew)
- [Text-to-Speech with Coqui](https://youtu.be/kltJbg9hH4s)
- [Live data from Google Sheets with API](https://www.youtube.com/watch?v=Y4ND9Y7IUJE)
- [Send captions to YouTube API](https://www.youtube.com/watch?v=E7HKbO6CP_c)
- [Get VSCode live data with API](https://www.youtube.com/watch?v=GqaIbSZe69o)
- [Translate with DeepL API](https://youtu.be/ryWBIEmVka4)

#### Inspiration
Out of ideas on what to do with URL/API Source? Here's a repo with 1,000s of public APIs https://github.com/public-apis/public-apis

### Dynamic Templating
The URL source supports both input and output templating using the [Inja](https://github.com/pantor/inja) engine.

Output templates include `{{output}}` in case of a singular extraction from the response or `{{output1}},{{output2}},...` in case of multiple extracted value. In addition the `{{body}}` variable contains the entire body of the response in case of JSON. Advanced output templating functions can be achieved through [Inja](https://github.com/pantor/inja) like looping over arrays, etc.

<div align="center">
<img width="50%" src="https://github.com/locaal-ai/obs-urlsource/assets/441170/2b7a4ceb-3c38-4afd-82b3-675c0fa8c5fe" />
</div>

The input template works for the URL (querystring or REST path) or the POST body

<div align="center">
<img width="50%" src="https://github.com/locaal-ai/obs-urlsource/assets/441170/ae6b9e04-ff5a-441b-a94c-427b1e7c76b3" />
</div>

Use the `{{input}}` variable to insert the output from a Text source. Inja advanced templates are available too.
A special function `strftime` is available for formatting the current time using conventions from C++ STL ([strftime](https://en.cppreference.com/w/cpp/chrono/c/strftime)), as well as `urlencode` which is useful for dynamic input in the querystring.

#### HTML Subset

The internal template renderer supports HTML4 and CSS with a [reduced subset of feautures](https://doc.qt.io/qt-6/richtext-html-subset.html).
It is quite powerful and can render tables and apply various styling to the text.

Image render is supported with the `<img />` tag, and external URLs are supported as well. For example `<img src="{{output}}" />` could be used to dynamically render an image URL coming from the response.


### Code Walkthrough
Watch an explanation of the major parts of the code and how they work together.
<div align="center">
  <a href="https://youtu.be/TiluUg1LxcQ" target="_blank">
    <img width="50%" src="https://github-production-user-asset-6210df.s3.amazonaws.com/441170/258929032-08f74e90-0260-41db-8674-94bd630855f8.jpeg" />
  </a><br/>
  https://youtu.be/TiluUg1LxcQ
</div>

Features:
- HTTP request types: GET, POST
- Request headers (for e.g. API Key or Auth token)
- Request body for POST
- Multiple dynamic inputs from several Text or Image sources (base64)
- Output parsing: JSON (JSONPointer & JSONPath), XML/HTML (XPath & XQuery), Key-Value, Regex and CSS selectors
- Update timer for live updating data
- Test of the request to find the right parsing
- Output styling (font, color, etc.) and formatting (via regex post processing)
- Output Image (via image URL or image data on the response)
- Output text to external Text Source and audio to external Media Source
- Output to multiple sources with one request (Output Mapping)
- Multi-value (array, union) parsed output capture, object unpacking (via Inja)
- Dynamic input aggregations (time-based, "empty"-based)
- Websocket support

Coming soon:
- Authentication (Basic, Digest, OAuth)
- More parsing options (CSV, etc.)
- More request types (HTTP PUT / DELETE / PATCH, and GraphQL)
- More output formats (Markdown, slim, reStructured, HAML, etc.)

Check out our other plugins:
- [Background Removal](https://github.com/locaal-ai/obs-backgroundremoval) removes background from webcam without a green screen.
- [Detect](https://github.com/locaal-ai/obs-detect) will find and track >80 types of objects in any source that provides an image in real-time
- [LocalVocal](https://github.com/locaal-ai/obs-localvocal) speech AI assistant plugin for real-time, local transcription (captions), translation and more language functions
- [Polyglot](https://github.com/locaal-ai/obs-polyglot) translation AI plugin for real-time, local translation to hunderds of languages
- 🚧 Experimental 🚧 [CleanStream](https://github.com/locaal-ai/obs-cleanstream) for real-time filler word (uh,um) and profanity removal from live audio stream

If you like this work, which is given to you completely free of charge, please consider supporting it on GitHub: https://github.com/sponsors/royshil

## Download
**This fork:** All eight platform/SDK jobs passed at source checkpoint `3c076ce` in the [verified Actions run](https://github.com/myrqyry/obs-urlsource/actions/runs/46088454412) (OBS 32.2.0 and 33.0.3; Linux x86_64, Windows x64, macOS Intel and Apple Silicon). The run produced eight downloadable test packages. Choose the package matching your installed OBS and architecture; CI artifacts are not tagged releases and may expire. The test packages contain the fork's hardening and shared data ABI. Upstream [releases](https://github.com/locaal-ai/obs-urlsource/releases) are separate and do not contain these changes.


## Building

Shared native CI compiles and packages Linux, Windows and macOS (Intel and Apple Silicon) against OBS 32.2.0 and 33.0.3. Local isolated OBS runtime checks exercised worker shutdown and shared snapshots on Linux; native interactive runtime acceptance on the other platforms is not established. See [shared qualification](.github/scripts/SHARED-CI.md).

Start by cloning this repo to a directory of your choice.

### Getting Submodules
Before compiling, you need to fetch all the submodules. After cloning the repository, run the following command in the root directory of the project:

```sh
git submodule update --init --recursive
```

This will initialize and fetch all the necessary submodules for the project.

### Mac OSX

Using the CI pipeline scripts, locally you would just call the zsh script. By default this builds a universal binary for both Intel and Apple Silicon. To build for a specific architecture please see `.github/scripts/.build.zsh` for the `-arch` options.

```sh
$ ./.github/scripts/build-macos -c Release
```

#### Install
The above script should succeed and the plugin files (e.g. `obs-urlsource.plugin`) will reside in the `./release/Release` folder off of the root. Copy the `.plugin` file to the OBS directory e.g. `~/Library/Application Support/obs-studio/plugins`.

To get `.pkg` installer file, run for example
```sh
$ ./.github/scripts/package-macos -c Release
```
(Note that maybe the outputs will be in the `Release` folder and not the `install` folder like `pakage-macos` expects, so you will need to rename the folder from `build_x86_64/Release` to `build_x86_64/install`)

### Linux (Ubuntu)

Use the CI scripts again
```sh
$ ./.github/scripts/build-ubuntu
```

Copy the results to the standard OBS folders on Ubuntu
```sh
$ sudo cp -R release/RelWithDebInfo/lib/* /usr/lib/x86_64-linux-gnu/
$ sudo cp -R release/RelWithDebInfo/share/* /usr/share/
```
Note: The official [OBS plugins guide](https://obsproject.com/kb/plugins-guide) recommends adding plugins to the `~/.config/obs-studio/plugins` folder.

### Windows

Use the CI scripts again, for example:

```powershell
> .github/scripts/Build-Windows.ps1 -Target x64 -CMakeGenerator "Visual Studio 17 2022"
```

The build should exist in the `./release` folder off the root. You can manually install the files in the OBS directory.


## This fork: Data Source and safer transport

The public fork preserves URL/API Source's original GPL license,
module identity (`obs-urlsource`, source type `url_source`), upstream history
and existing input/output mappings. It is based on upstream 0.4.0
(commit 3c6f53a).

### HTTP transport hardening

HTTP(S) requests and HTTP(S) image downloads require TLS peer and hostname
verification for HTTPS, including previously saved configurations. Use a
trusted CA for private HTTPS servers. The verify-peer checkbox is informational.
HTTP remains available, including loopback APIs; credentials over plain HTTP
are not encrypted. HTTP requests cannot use other cURL protocols or follow
redirects. Connect timeout is 5 seconds and total transfer timeout 30 seconds.
HTTP response and image-download bodies are limited to 32 MiB before parsing.
The main HTTP polling worker cancels in-flight transfers on source stop,
discards stopped results, and wakes promptly from its timer. Request headers
and cURL handles are released on early returns. HTTP failures no longer log
the complete URL or response body through the transport error path.

This is not a complete security audit: WebSocket TLS support, template and parser resource usage, explicit local-file reads, image decoding, credential storage, auxiliary download cancellation and dynamic source input capture still need review. The fork does not impose a local-only network restriction.
The optional shared-data provider ABI is described below.

### Linux development and tests

```sh
git submodule update --init --recursive
cmake -S . -B build-local -G Ninja -DENABLE_FRONTEND_API=ON -DENABLE_QT=ON -DUSE_SYSTEM_CURL=ON -DCMAKE_BUILD_TYPE=Release
cmake --build build-local -j3
python3 tests/run-http-policy-test.py
```

The policy test compiles against system libcurl and runs against disposable
loopback HTTP and self-signed HTTPS servers. Tests include success, response
limits, overflow, timeout, cancellation, unsupported protocols and untrusted
TLS. The native OBS smoke fixture is in tests/http-native-probe.cpp and
tests/http-native-server.py. Build the probe against libobs, obs-frontend-api
and Qt6 Widgets; run alongside the fork only in a disposable OBS profile,
with URLSOURCE_TEST_ROOT pointing to the fixture server directory. The probe
creates a loopback JSON source with a file mapping and removes a source during
a deliberately stalled request. Check URLPROBE log lines and exit status.
Linux OBS 32.2.0 verified; other platforms are not qualified.


### Source lifecycle and WebSocket sessions

Each source has a worker which sleeps on a condition variable when inactive
(unless background operation is explicitly enabled). Requests and mappings
use an immutable settings generation. Real settings changes cancel the old
generation and wake the worker; duplicate updates do not reset it. The
request's mutable inputs, sequence counter and WebSocket session belong to
the worker alone. Request Builder and Output Mapping edit private drafts.
No worker mutex is held while applying OBS output mappings. A cancelled
generation does not begin new output mappings after observing cancellation;
actions already dispatched cannot be undone.

The existing activation/deactivation callbacks determine whether the source
runs in the foreground. This is OBS activity, not independent display or
preview visibility tracking. Each source still owns one sleeping worker
thread; cross-source scheduling/deduplication is not implemented. Changing
configuration or deactivating a non-background source resets its request
runtime, including the input aggregation history. Poll intervals are clamped
to the supported 100–1,000,000 ms range; scheduling uses a monotonic clock.
Malformed input/output mapping JSON does not crash the worker.

WebSocket connections use scoped ownership, close on replacement or stop,
reconnect after failure at the next configured poll, and cap messages at
32 MiB. Connect/response waits are bounded at five seconds and check source
cancellation every 50 ms. Teardown stops and joins the underlying Asio loop
rather than waiting indefinitely for the peer's close handshake. The
upstream non-TLS `ws://` transport is retained: `wss://` is not implemented,
and request/reply semantics are not a general push-subscription API. No
automatic retry of an individual side-effecting message is performed.
The Request Builder's Test Request snapshots GUI settings before launching
an owned worker; closing the dialog cancels and joins it. HTTP/WebSocket
waits are interruptible, but file I/O, source capture, parsers and auxiliary
image fetching still have their existing cancellation limitations.

Additional tests (Linux, requires Python websockets and Xvfb for the native
probe):

```sh
c++ -std=c++17 -pthread -Isrc tests/worker-state-test.cpp -o /tmp/urlsource-worker-test
/tmp/urlsource-worker-test
bash tests/run-worker-native-test.sh
```

The native test creates a fresh disposable OBS profile and loopback servers,
changes a running source from stalled HTTP to successful HTTP to WebSocket,
switches away from a stalled WebSocket exchange, checks that every socket
closes, then exercises the actual Request Builder success/cancel UI.
No production scene or profile is used. The native test asserts its log
checks and process exit status, and preserves the evidence directory.


### Shared parsed data (optional provider ABI v1)

In URL Source properties, enable **Share parsed data with OBS plugins** to
make the latest parsed result available to other native plugins inside the
same OBS process. Sharing defaults to off, including on existing sources.
It does not expose request configuration, credentials, headers or transport
metadata. However, selected response data itself may be sensitive: enable
sharing only for values intended for other installed plugins. This is
cooperative in-process access, not an isolation or permissions boundary.

To use a source solely as a data provider, remove all output mappings and
enable sharing. It does not render a frame in that configuration. Enable
Run while not visible if the provider must keep polling while inactive.
Consumers do not activate the source or schedule requests.

**Consumer contract:** copy the C-compatible header
[`src/snapshot-api.h`](src/snapshot-api.h). Resolve the optional symbol
`urlsource_snapshot_v1` from the already loaded `obs-urlsource` module
using OBS's module/library APIs. Use the OBS source UUID (not the mutable
display name) to select a provider. No link-time dependency is required.
Example, from a C++ OBS consumer:

```cpp
#include "snapshot-api.h"
#include <obs-module.h>
#include <util/platform.h>
#include <vector>

// Call only while the provider is loaded; missing provider is normal.
auto *module = obs_get_module("obs-urlsource");
auto snapshot = module ? reinterpret_cast<urlsource_snapshot_v1_fn>(
    os_dlsym(obs_get_module_lib(module), "urlsource_snapshot_v1")) : nullptr;
if (snapshot) {
    std::vector<char> data(URLSOURCE_SNAPSHOT_MAX_BYTES + 1);
    uint64_t sequence = 0, ageMs = 0;
    const size_t n = snapshot(sourceUuid, data.data(), data.size(),
                              &sequence, &ageMs);
    if (n && n <= data.size() && ageMs < 5000) {
        // Parse data.data() as JSON. Use sequence to detect new results.
    }
}
```

The call is thread-safe, copies into caller-owned memory, and never fetches
or waits for network I/O. Return value includes the terminating NUL; zero
means unavailable, and an undersized or null buffer returns the required
size without a partial write. Optional sequence and age (monotonic
milliseconds) refer to that same snapshot. A size query and a later copy
can see different snapshots; check the returned size again. Sequence
increases on publication, is scoped to the live source instance, and may
reset if the source is destroyed and recreated.

Payload is JSON, limited to 256 KiB (excluding NUL); oversized data is
unavailable rather than truncated. A JSON Pointer selection preserves
JSON types; JSON with no selector or postprocessing exposes the entire
parsed JSON value. JSONPath, regex and other textual parsers expose their
selected strings (or an array of strings when multiple results are
selected). Key-value data without postprocessing exposes an object with
string values. With postprocessing the snapshot uses the resulting
parsed strings. Binary image/audio responses are not exported by v1.
An empty selection may be an empty array, not the raw response. JSON null
is a valid result distinct from unavailable. The API never includes a
separate copy of an unselected response body.

When OBS applies a changed configuration, disables sharing, deactivates
a non-background source, or removes/destroys the source, the old snapshot
is invalidated. Failed requests, unsupported binary results and oversize
results also invalidate it; benign input skips keep the last successful
snapshot with increasing age. Consumers should enforce their own age
limit and avoid treating unavailable as a zero value. A data snapshot is not confirmation that an existing output mapping succeeded. Already dispatched mappings cannot be undone.

This shares one provider's result among consumers; it does not merge
identical requests across multiple URL Sources, or add subscriptions,
credentials storage, or new network services. No actual HyperShader,
Timeline or Aftermarket consumer is included yet.

Tests:

```sh
c++ -std=c++17 -pthread -Isrc tests/snapshot-test.cpp -o /tmp/urlsource-snapshot-test
/tmp/urlsource-snapshot-test
bash tests/run-snapshot-native-test.sh
```

The native probe is a separately compiled OBS module which resolves the
symbol dynamically, uses concurrent readers, verifies the UUID through a
rename, checks selected JSON types, short-buffer behavior, freshness,
invalidation and removal, and counts requests at a disposable local server.

# libhtml_view (Help pages viewer)

This module registers and runs the game's Help pages screen. It also initializes the PSP networking and HTTP/HTTPS services used by the viewer.

## Status

This first batch replaces 9 of the module's 16 functions: module registration, the main loop, the empty exit callback, and the network/HTTP startup and teardown routines. The language mapping, URL and save-path helpers, and viewer callbacks remain generated for the next batch.

The Help screen has not been reached by a recorded replay, so the lifecycle and network swaps are not runtime-verified. They preserve the EU-generated call order, arguments, error returns, and cleanup paths.

## Network setup

The module loads network utility modules 1, 3, 4, 5, 6, and 7, then initializes `sceNet`, `sceNetInet`, `sceNetResolver`, `sceNetApctl`, SSL, HTTP, HTTPS certificates, and the system cookies. Teardown runs these services in reverse order. A failed initialization returns the original error after the same cleanup calls as the generated function.

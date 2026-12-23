# Upstream

- Project: `opendroneid-core-c`
- Repository: https://github.com/opendroneid/opendroneid-core-c
- Commit: `4b266c7c33e5299bfbe8427ed8518e869e3a7d7f`
- Commit date: 2026-02-10
- License: Apache-2.0

Vendored files:

- `libopendroneid/opendroneid.c`
- `libopendroneid/opendroneid.h`
- `LICENSE`

Only the core message encoder/decoder is included. WiFi, MAVLink, examples, and
upstream tests are excluded because this project uses its own transport layer.

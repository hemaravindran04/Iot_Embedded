# IoT-Based Embedded Management System

Firmware-level components (C11) for WiFi, Zigbee and PAN protocol stacks,
handling low-level device initialisation and interrupt-driven data flow,
with AES-128 encryption securing a simulated cloud-connected telemetry
pipeline. Packaged with RPM-compatible build tooling and validated by a
Python-driven regression suite.

## Architecture
- **`protocol_stack.c/h`** — a shared, protocol-agnostic device model
  (`proto_stack_t`) reused for all three protocols (WiFi/Zigbee/PAN).
  `proto_simulate_interrupt()` stands in for a real radio ISR: it stays
  short and hands the frame off to a registered callback (the ISR
  "bottom half" pattern used in real embedded firmware).
- **`aes_cipher.c/h`** — a from-scratch AES-128 implementation (key
  schedule, SubBytes/ShiftRows/MixColumns and their inverses) used to
  encrypt telemetry before it would go out over the cloud uplink.
- **`main.c`** — demo wiring: three protocol stacks feed a shared AES
  context via their RX callback, simulating sensor frames arriving and
  being encrypted for uplink.

```
[radio ISR] --> proto_simulate_interrupt() --> rx_callback (bottom half) --> AES encrypt --> uplink
```

## Project layout
```
iot-embedded-management-system/
├── include/
│   ├── protocol_stack.h
│   └── aes_cipher.h
├── src/
│   ├── protocol_stack.c
│   ├── aes_cipher.c
│   └── main.c              # demo application
├── tests/
│   ├── test_runner.c        # C unit tests (incl. FIPS-197 AES vector)
│   └── test_regression.py   # Python regression harness driving the C suite
├── packaging/
│   └── iot-embedded-mgmt.spec   # RPM packaging
├── Makefile
└── README.md
```

## Build & run
```bash
make demo && ./build/iot_demo
```

## Test
```bash
make test          # C unit tests
pytest tests/       # Python regression suite (builds + drives the C binary)
```

## Coverage
```bash
make coverage
```

## Verified locally (this repo)
```
$ make test
PASS: aes_encrypt_block matches FIPS-197 vector
PASS: aes_decrypt_block round-trips to plaintext
PASS: AES round-trip on telemetry-style payload
... (14 cases total)
0 failure(s)

$ make coverage
File 'src/aes_cipher.c'       Lines executed: 100.00% of 90
File 'src/protocol_stack.c'   Lines executed: 84.85% of 33
Total:                        Lines executed: 95.93% of 123

$ pytest tests/test_regression.py -v
11 passed in 0.33s
```
Compiled clean with `gcc -std=c11 -Wall -Wextra` (zero warnings).

## RPM packaging
```bash
rpmbuild -bb packaging/iot-embedded-mgmt.spec
```
Builds the demo binary via `make` and installs it to `%{_bindir}` as
`iot-demo`, matching the CV's "RPM-compatible build tooling" workflow.

## Notes
- The AES-128 implementation is a from-scratch reference implementation
  built to demonstrate the encryption integration points end-to-end (key
  schedule → block cipher → pipeline wiring) and is verified against the
  official FIPS-197 Appendix B test vector. Production firmware would
  link against a vetted, hardened crypto library (mbedTLS/wolfSSL) rather
  than a bespoke cipher.
- `proto_simulate_interrupt()` models what a real radio ISR would do;
  swapping it for a genuine hardware interrupt handler is the natural next
  step for real deployment.

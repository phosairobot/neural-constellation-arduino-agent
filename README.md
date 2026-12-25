# Neural Constellation

**Make AI activity visible.**

[![ESP32-S3](https://img.shields.io/badge/ESP32--S3-Arduino_Nano-24292f?logo=espressif)](https://docs.arduino.cc/hardware/nano-esp32/)
[![PlatformIO](https://img.shields.io/badge/PlatformIO-supported-orange?logo=platformio)](https://platformio.org/)
[![C++](https://img.shields.io/badge/C++-11%2B-blue?logo=cplusplus)](https://isocpp.org/)
[![Python](https://img.shields.io/badge/Python-3.11%2B-blue?logo=python)](https://www.python.org/)
[![Claude Code](https://img.shields.io/badge/Claude_Code-hooks_supported-d97757)](https://docs.anthropic.com/en/docs/claude-code/hooks)
[![OpenAI Codex](https://img.shields.io/badge/OpenAI_Codex-hooks_supported-111111)](https://learn.chatgpt.com/docs/hooks)
[![Google Antigravity](https://img.shields.io/badge/Google_Antigravity-native_hooks-4285F4)](https://antigravity.google/docs/hooks/)

![Neural Constellation concept: a violet agent star and colorful tool stars form a glowing constellation](docs/assets/hero.svg)

Neural Constellation is an open hardware and software project that turns observable AI coding-agent activity into a living, physical constellation of light. As you work with Claude Code, OpenAI Codex or Google Antigravity, local provider hooks send a small set of sanitized event metadata to an Arduino Nano ESP32. Its display draws sessions, agents, tools and their relationships as stars, luminous connections and traveling particles. An optional straight strip of eight addressable LEDs expresses system energy.

The result is ambient generative artwork that makes activity visible without showing prompts, code or terminal output. Provider hooks are optional; the firmware also includes a standalone visual demo and an event simulator.

> **Illustrations:** The images in this README are original conceptual diagrams, not photographs or screenshots of hardware.

## Features

- Claude Code, OpenAI Codex and Google Antigravity local hook adapters, with provider-specific coverage limits.
- Persistent ambient artwork plus a separate event-driven operational layer.
- Sessions, primary agents, observable subagents and tool activity represented as graph entities.
- Semantic colors, dynamic graph physics, traveling energy particles, retained visual memory and gradual fading.
- Optional eight-pixel linear LED energy visualization (separate LED-enabled firmware environments).
- Local Python TCP event collector that exclusively accesses USB serial.
- Interactive, random and named-scenario event simulator; no AI provider needed.
- Project-level and user-global provider hook installation, preview, status and selective removal.
- Privacy-preserving normalized metadata; details and limits are in [Privacy](#privacy).

## What the display means

The artwork presents only activity a provider hook can observe. It does not expose hidden model reasoning. Each illustration below is shown at full content width so the star field and labels remain clear on smaller screens.

### Ambient universe

![Muted ambient stars and glowing connections remain visible in an empty black universe](docs/assets/ambient-universe.svg)

The dim blue-violet layer is always present. Its slow movement and soft glow give the display a living background even when no operational agent is active.

### Session nebula

![A cyan session marker anchors a violet main agent and its operational constellation](docs/assets/session-nebula.svg)

Each observed session forms its own cluster. A cyan marker identifies the session; the larger violet star is the primary agent.

### Tool activity

![A prominent violet main agent connects to glowing blue read, cyan search, orange write and amber shell stars](docs/assets/tool-activity.svg)

Tool starts add semantic satellites and traveling pulses. Provider adapters expose different tool detail, so some activity may appear as a generic tool or pulse instead of a read, search or write node.

### Multi-agent collaboration

![Two magenta subagents branch from a violet main agent, each connected to tool stars](docs/assets/multi-agent.svg)

Magenta branches represent observed subagent activity. The illustration shows a main agent, two child agents and their tool edges explicitly; unobserved parent relationships are never guessed.

### Parallel sessions

![Two separate constellations each show a cyan session marker, violet main agent and colored tools](docs/assets/parallel-sessions.svg)

Independent sessions occupy separate regions, each with its own session marker, main agent and semantic tool nodes. The firmware keeps entity storage bounded, so capacity is finite.

### Energy propagation

![White-cyan particles travel from a violet agent toward connected blue and cyan tool nodes](docs/assets/energy-propagation.svg)

Bright particles move along their own graph connections. The arrowheads indicate direction from the agent toward the tool activity.

### Visual memory

![Four matching graph snapshots show active work, completion pulse, retained memory and gradual fade](docs/assets/visual-memory.svg)

The same graph structure remains recognizable across the lifecycle. Firmware keeps an entity active for at least 3 seconds, shows a 1 second completion pulse, then holds visual memory for 30 seconds at 60% brightness. Agent and tool fades last 15 seconds; session fades last 20 seconds. These are configuration durations, not provider response-time guarantees.

### Semantic colors

The firmware palette is authoritative. Some events create or update graph nodes; others create pulses or completion effects without adding a new node.

![Two-row semantic color legend: agent, read, search, write/edit, shell, subagent, error and completion](docs/assets/semantic-colors.svg)

Violet marks primary-agent and prompt activity; blue read operations; cyan search operations; orange write/edit operations; amber/yellow shell commands; magenta subagents; red observable errors; and white completion effects. Ambient stars use muted blue-violet tones. Some events create nodes while others pulse or update existing entities. Provider adapters may not expose every category: Codex currently classifies tool names conservatively and does not infer read/search/write intent from shell text.

## Optional LED energy strip

**The display shows the structure of the constellation. The LED strip expresses its energy.**

The optional output is a straight line of eight addressable LEDs on physical D7 (ESP32 GPIO10). Its implemented effects include ambient breathing, agent activity waves, semantic tool-colored packets, overlapping activity, error pulses, completion waves and a gradual return to inactivity.

![Six physical-looking linear eight-LED states: ambient, agent, semantic tool, concurrent, error and completion](docs/assets/led-energy-strip.svg)

The current wiring connects strip VCC to the Nano ESP32 VUSB (OUT) pin and strip GND to common GND. VUSB exposes USB power and is available only while the board is powered over USB. Its available current depends on the USB source, cable, board path and other loads; check the exact strip datasheet and USB power budget before use. This eight-pixel connection does not establish support for longer strips or higher current loads. An external regulated supply may be needed when the strip's requirements exceed the available USB budget. The strip chipset and color order remain unverified, and integrated LCD-plus-LED operation still requires validation.

## Hardware

| Part | Required? | Notes |
|---|---:|---|
| Arduino Nano ESP32 | Yes | Selected PlatformIO board is `arduino_nano_esp32`. VUSB (OUT), identified as VBUS in Arduino's board documentation, carries USB power only while the board is USB-powered. |
| ILI9341 SPI TFT | Yes | Native resolution 240 × 320; firmware uses landscape orientation. |
| USB data cable | Yes | Connects the board for programming and serial event input. |
| Eight-pixel addressable LED strip | Optional | Linear layout; DIN is physical D7 / GPIO10, VCC connects to VUSB (OUT), and GND connects to common GND. Check the exact strip requirements and available USB current before connecting. |
| External regulated LED supply | Conditional | Use only if required by the strip's voltage/current needs or if the USB power budget is insufficient. Follow the strip and board guidance; keep grounds common and do not tie power outputs together. |
| Level conversion and protection components | Conditional | Use only as required by the actual strip input and electrical specifications. No such components are assumed to be installed. |
| Connecting wires | Yes | For the display and optional strip. |
| Enclosure | Optional | Mechanical design is up to the builder. |

Verified display GPIO assignments:

| Signal | Arduino Nano ESP32 pin | ESP32-S3 GPIO |
|---|---|---:|
| LCD SCLK | D13 | 48 |
| LCD MOSI | D11 | 38 |
| LCD CS | D10 | 21 |
| LCD DC | D8 | 17 |
| LCD RESET | D9 | 18 |
| LCD MISO | Not connected | — |
| LCD backlight | Existing unmanaged configuration | — |
| LED DIN | D7 | 10 |
| LED VCC | VUSB (OUT) | — |
| LED GND | Common GND | — |

Arduino documents the Nano ESP32 USB output as VBUS (the board's VUSB/OUT connection): it is powered directly from USB, is inactive when the board is powered through VIN, and follows the USB supply range of 4.4–5.5 V. The datasheet does not define a universal current allowance for an LED strip. Confirm the strip's voltage and worst-case current against the USB source, cable and shared board load. Do not power the strip from a GPIO or assume VUSB supports arbitrary strip length/current. [Arduino Nano ESP32 datasheet](https://docs-content.arduino.cc/resources/datasheets/ABX00083-datasheet.pdf) · [Arduino VUSB/VBUS guidance](https://support.arduino.cc/hc/en-us/articles/360014779679-Supply-USB-power-via-the-VUSB-VBUS-or-5V-pin-on-Nano-boards).

Use the [hardware guide](docs/HARDWARE.md) for the complete fixed LCD configuration and [LED guide](docs/LED_STRIP.md) for the separate optional output.

## Compatibility and requirements

| Provider / surface | Status |
|---|---|
| Claude Code hooks | Implemented and physically tested; compatibility across versions and configurations requires further validation. |
| OpenAI Codex hooks | Implemented; Codex activity has been visualized on the physical display. Compatibility with individual client surfaces and versions remains unverified. |
| Google Antigravity native hooks | Implemented and automatically validated with sanitized fixtures and the firmware parser. Physical validation and individual client/version compatibility remain pending. |
| Antigravity App, CLI, standalone IDE and documented ACP-based IDE integrations | Native hook locations and execution model are documented by Google; project runtime versions and physical behavior have not been individually validated. |
| Remote/cloud agent sessions | Not supported by these local command hooks. |
| macOS | Host development and integration environment used for validation. |
| Linux | Not yet certified by this project. The Python collector uses standard local TCP and pyserial; validate your setup. |
| Windows | Not verified or claimed as supported. |

Software: Python 3.11+, PlatformIO Core, Arduino framework for ESP32, LovyanGFX 1.3.1 and ArduinoJson 6.21.5. LED-enabled builds also use FastLED 3.10.8. The provider hook installer uses Python 3.11+ and the local collector uses `pyserial` from `requirements-collector.txt`.

## Getting started

These steps build and upload firmware. Uploading is an explicit action in the command below; inspect the target port and wiring before running it.

### 1. Clone the repository

```sh
git clone https://github.com/phosairobot/neural-constellation-arduino-agent.git
cd neural-constellation-arduino-agent
```

### 2. Connect the hardware

Wire the Nano ESP32 and ILI9341 according to the verified table above and [hardware guide](docs/HARDWARE.md). For the optional eight-pixel strip, connect DIN to D7/GPIO10, VCC to VUSB (OUT), and GND to common GND. Before connecting it, confirm the strip voltage and current requirements against the USB source and board load. Use a separate regulated supply with common ground only when the strip's requirements exceed the available USB budget; do not connect supply outputs together.

### 3. Build and upload firmware

Install PlatformIO Core, then choose the environment matching your setup:

| Use | Environment |
|---|---|
| LCD-only standalone visual demo (recommended first build) | `arduino_nano_esp32` |
| LCD with event input from collector | `arduino_nano_esp32_serial` |
| LCD and optional LED strip with event input | `arduino_nano_esp32_serial_led` |
| Standalone demo plus optional LED strip | `arduino_nano_esp32_demo_led` |
| LCD wiring/RGB diagnostics | `arduino_nano_esp32_display_diagnostic` |
| LED strip diagnostics | `arduino_nano_esp32_led_diagnostic` |
| LCD serial counters for troubleshooting | `arduino_nano_esp32_serial_debug` |

Build the serial LCD mode:

```sh
pio run -e arduino_nano_esp32_serial
```

After confirming the selected board and port, upload it:

```sh
pio run -e arduino_nano_esp32_serial -t upload
```

The plain `arduino_nano_esp32` environment is the easiest LCD-only visual demo. The two diagnostic environments are for hardware checks, not everyday provider use. See [protocol modes](docs/EVENT_PROTOCOL.md) and [LED build modes](docs/LED_STRIP.md).

### 4. Set up Python

From the repository root, create a local environment and install the collector dependency:

```sh
python3 -m venv .venv
source .venv/bin/activate
python -m pip install -r requirements-collector.txt
```

### 5. Install provider hooks

Preview and install hooks for the current project. Installation previews changes and asks for confirmation:

```sh
./install-hooks.sh --provider both --project "$PWD" --dry-run
./install-hooks.sh --provider both --project "$PWD"
```

To configure a different project, use its path in `--project`; project-specific settings are stored there. `--global` installs for the current user across projects. See [Provider installation](#provider-installation) and each provider guide for details.

### 6. Start the collector

Find the board's serial device and start the local collector (replace the example port):

```sh
python -m collector ports
python -m collector run --serial-port /dev/cu.usbmodemXXXX
```

Linux device names commonly look like `/dev/ttyACM0`; select the actual device shown by `ports`. Keep the collector running in this terminal. It owns USB serial, accepts local TCP events on `127.0.0.1:8765`, and reconnects if the device disconnects.

### 7. Start a configured provider

In another terminal, enter the configured project and launch Claude Code, Codex or Antigravity normally. Work as usual; observed lifecycle and tool events appear on the LCD. Hook installation does not start the collector or change provider permissions. Review project hooks through the provider's normal trust and hook-management interface.

## Provider installation

The installer supports interactive selection or explicit CLI options. Project installation writes project-scoped provider configuration; global installation writes user-scoped configuration and can apply in other projects. It previews changes, confirms before writes, backs up changed files privately and preserves unrelated settings/hooks.

```sh
# Interactive menu
./install-hooks.sh

# Explicit providers: claude, codex, antigravity, both (Claude + Codex), or all
./install-hooks.sh --provider claude --project "$PWD" --dry-run
./install-hooks.sh --provider codex --project "$PWD" --dry-run
./install-hooks.sh --provider antigravity --project "$PWD" --dry-run
./install-hooks.sh --provider both --project "$PWD" --dry-run
./install-hooks.sh --provider all --project "$PWD" --dry-run

# Install after reviewing the preview
./install-hooks.sh --provider claude --project "$PWD"
./install-hooks.sh --provider codex --project "$PWD"
./install-hooks.sh --provider antigravity --project "$PWD"
./install-hooks.sh --provider both --project "$PWD"
./install-hooks.sh --provider all --project "$PWD"

# User-global configuration
./install-hooks.sh --provider all --global --dry-run
./install-hooks.sh --provider all --global

# Inspect status and remove only this installer's marked hooks
./install-hooks.sh --provider both --project "$PWD" --status
./install-hooks.sh --provider both --project "$PWD" --uninstall --dry-run
./install-hooks.sh --provider both --project "$PWD" --uninstall
./install-hooks.sh --provider both --global --uninstall
```

Example for a separate codebase:

```sh
./install-hooks.sh --provider claude --project "$HOME/src/my-app" --dry-run
./install-hooks.sh --provider claude --project "$HOME/src/my-app"
```

Claude project settings are stored in `.claude/settings.local.json`; Codex project hooks use `.codex/hooks.json`; Antigravity native hooks use `.agents/hooks.json`. Antigravity global hooks use `~/.gemini/config/hooks.json`. Global locations and scope precedence are provider-specific. The installer uses absolute paths to this checkout and its selected Python interpreter, so rerun installation after moving either. Read the [Claude](docs/CLAUDE_CODE_INTEGRATION.md), [Codex](docs/CODEX_INTEGRATION.md) and [Antigravity](docs/ANTIGRAVITY_INTEGRATION.md) guides for exact scope and event behavior.

## Daily usage

After setup, normal use is:

1. Connect the Arduino.
2. Start the collector: `python -m collector run --serial-port /dev/cu.usbmodemXXXX`.
3. Launch your configured Claude Code, Codex or Antigravity project.
4. Work normally.

Stop the collector with **Ctrl+C**. To identify a port, run `python -m collector ports`; close other serial monitors because only one process should own the USB device.

For example, ask your agent to find where a setting is defined and update its default. The session and main agent become visible first; observable tool starts add semantic satellites or energy pulses; completed work leaves a brief trace that fades.

## Demo without an AI provider

With `arduino_nano_esp32` firmware, the display runs its standalone ambient/demo activity. To drive the SERIAL firmware, use the simulator. The collector must be the only process using USB serial for TCP mode:

```sh
# Start collector in one terminal
python -m collector run --serial-port /dev/cu.usbmodemXXXX

# In another terminal: interactive events
python3 tools/event_simulator.py --transport tcp --mode manual

# Random activity
python3 tools/event_simulator.py --transport tcp --mode random --seed 42 --duration 180

# Spatial/graph validation scenario
python3 tools/event_simulator.py --transport tcp --mode scenario --scenario galaxy-validation
```

For direct serial testing, stop the collector first, then run:

```sh
python3 tools/event_simulator.py --port /dev/cu.usbmodemXXXX --mode manual
```

Direct serial simulation and the collector must never open the same USB port at the same time. More scenarios and options are documented in [Event Protocol](docs/EVENT_PROTOCOL.md) and [Collector](docs/COLLECTOR.md).

## How it works

![Architecture from Claude Code, OpenAI Codex and Google Antigravity through Python collection, USB serial and embedded processing to LCD and optional LED outputs](docs/assets/architecture.svg)

Provider adapters normalize a small allowlist of event fields into provider-independent JSON Lines. A local Python collector validates events, keeps a bounded in-memory queue and exclusively owns USB serial. Firmware parses accepted records into bounded session/agent/tool graph entities; physics and rendering update the ambient and operational layers independently. The optional LED energy engine consumes accepted activity events without driving graph layout.

There are no TCP or firmware acknowledgements in protocol v1. A successful host write does not prove that the firmware accepted an event. See [Architecture](docs/ARCHITECTURE.md) for technical details.

## Configuration and customization

Start with these source files; defaults remain bounded and are compiled into firmware:

| Customize | File |
|---|---|
| Palette, star colors, glow, brightness and background balance | [`include/VisualConfig.h`](include/VisualConfig.h) |
| Graph placement, connection and node behavior | [`include/PhysicsConfig.h`](include/PhysicsConfig.h), [`include/GraphEngine.h`](include/GraphEngine.h) |
| Node persistence and fade timing | [`include/VisualConfig.h`](include/VisualConfig.h) |
| LED brightness, colors, pulse timing and effect limits | [`include/LedConfig.h`](include/LedConfig.h) |
| Collector queue, port and timeouts | [`collector/config.py`](collector/config.py) or CLI flags |

For example, choose a palette preset by changing `visual_config::kActivePalettePreset`, or adjust `led_config::kMaxBrightness` within its `uint8_t` range after checking the strip's electrical requirements. See [Visual Engine](docs/VISUAL_ENGINE.md) and [LED Strip](docs/LED_STRIP.md) for the relevant parameters.

## Privacy

The device receives sanitized event metadata such as opaque session/agent/tool identifiers, lifecycle event types and selected tool categories. The integrations do not need to transmit raw prompts, source code, file contents, terminal output, tool arguments/results or credentials to the collector or device. Provider adapters inspect only the fields needed for their supported event mapping; the collector validates an explicit normalized schema and logs fixed status/counter information rather than payloads.

Hook callbacks and the collector run on your machine, while each AI provider may process requests under its own service model. Local TCP is loopback-only and has no authentication; use it only with trusted local processes. Hook availability, delivery and lifecycle ordering vary by provider and version, and protocol v1 has no end-to-end acknowledgement. Review provider permissions and configuration before installing hooks.

## Troubleshooting

- **Arduino not detected:** check the USB data cable, board connection and `python -m collector ports`; select the listed device.
- **Collector cannot open serial:** close serial monitors and direct simulator processes, confirm the port, and check that `pyserial` is installed in the active `.venv`.
- **Agent activity is not displayed:** use `arduino_nano_esp32_serial` or `arduino_nano_esp32_serial_led`, start the collector, verify project/global hook scope and provider trust, then inspect collector status. Host writes are not firmware acknowledgements.
- **Duplicate or rejected events:** lifecycle references and duplicate IDs are validated; restart a fresh provider session after a board reset and review the [event protocol](docs/EVENT_PROTOCOL.md).
- **LED colors are wrong:** verify the actual strip model and color order; the current GRB setting is provisional. See [LED troubleshooting](docs/LED_STRIP.md).
- **Wrong firmware mode:** base environment is standalone DEMO; `_serial` reads event input. Use the exact environment names listed above.

See [Collector](docs/COLLECTOR.md), the [Claude](docs/CLAUDE_CODE_INTEGRATION.md), [Codex](docs/CODEX_INTEGRATION.md) and [Antigravity](docs/ANTIGRAVITY_INTEGRATION.md) integration guides, and [hardware diagnostics](docs/HARDWARE.md) for more detail.

## Development and contributing

Repository map: `src/` and `include/` contain firmware and bounded engines; `collector/` contains the local Python service; `integrations/` and `install-hooks.sh` contain provider adapters and setup; `tools/` has simulator utilities; `test/` has Python and native checks; `docs/` contains hardware, protocol and design guides.

Build firmware with PlatformIO, for example:

```sh
pio run -e arduino_nano_esp32
pio run -e arduino_nano_esp32_serial
pio run -e arduino_nano_esp32_demo_led
pio run -e arduino_nano_esp32_serial_led
```

Run the Python suite:

```sh
python3 -m unittest discover -s test/python -v
```

Representative native checks:

```sh
c++ -std=c++11 -O2 -Wall -Wextra -pedantic -Iinclude \
  src/LedEnergyEngine.cpp test/native/test_led_energy.cpp \
  -o /tmp/neural-constellation-led-tests
/tmp/neural-constellation-led-tests

c++ -std=c++11 -O2 -Wall -Wextra -pedantic -Iinclude \
  src/GraphEngine.cpp src/PhysicsEngine.cpp src/ConstellationEngine.cpp \
  src/EventEngine.cpp test/native/test_graph_physics.cpp \
  -o /tmp/neural-constellation-graph-tests
/tmp/neural-constellation-graph-tests
```

Native protocol and test boundaries are in [`test/README`](test/README). Contributions are most useful when they preserve the generative-art direction, keep embedded memory bounded, avoid blocking execution paths, include focused tests where appropriate, and update the relevant technical documentation. Do not include real provider payloads, credentials or private configuration in examples or test fixtures.

## Documentation

- [Hardware and wiring](docs/HARDWARE.md)
- [Architecture](docs/ARCHITECTURE.md)
- [Visual engine](docs/VISUAL_ENGINE.md)
- [Event protocol](docs/EVENT_PROTOCOL.md)
- [Local collector](docs/COLLECTOR.md)
- [Claude Code integration](docs/CLAUDE_CODE_INTEGRATION.md)
- [OpenAI Codex integration](docs/CODEX_INTEGRATION.md)
- [Google Antigravity integration](docs/ANTIGRAVITY_INTEGRATION.md)
- [Optional LED strip](docs/LED_STRIP.md)
- [Development roadmap](docs/ROADMAP.md)

No license file is present in this repository, so no license is asserted here.

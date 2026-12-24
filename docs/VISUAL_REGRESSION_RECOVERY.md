# M05 physical visual regression recovery

> 2026-12-24 lifecycle update: operational entities now retain completed visual memory with configurable 1.5s birth, 3s minimum activity, 1s completion pulse, 30s memory at 60% brightness and 15s fade (sessions 20s). Historical traces are reclaimed oldest-first before rejecting active work. See [visual lifecycle](VISUAL_LIFECYCLE.md) for precise timing, capacity analysis and hardware retest. M05 remains open; M06 is not started.


Owner review of `23366d7` FAILED: ambient nearly invisible, no visible links/particles, only blue operational nodes, unrecognizable other effects. M05 remains open; M06 is not authorized. Corrections below require another owner physical review.

## Evidence and corrective changes

Compared `2f7f4ed` (approved M02 radial renderer), `8f1211d` (immediately preceding dual layers), and `23366d7`. The radial exponential lookup, core tint, RGB565 format and LCD setup are preserved. SerialProtocol was unchanged by the dual-layer commit; its exact `tool` strings map to enum values: other/read/write/edit/shell/search. No provider model event exists; prompt_received is the supported violet activity cue.

| Owner problem | Concrete code cause | Correction | Automated evidence | Physical requirement |
|---|---|---|---|---|
| Ambient nearly invisible | Muted RGB near 100, saturation .42, brightness .22, core .48, halo .20 and low energy compound. Halo RGB values fall near/below RGB565 channel steps (8/4/8). All roles were reduced to radius 1/glow 4. | Approved saturated palette, saturation 1, brightness .42, core 1, halo .95 × .42 (about .40), glow 9; radial algorithm preserved. | Shared RGB565 and graph connection data tests; builds. | Confirm star/glow hierarchy and subdued visibility. |
| Ambient links invisible | .16 link factor multiplies .36–.70 energy and muted colors, giving very low RGB output. | .52 link factor gives roughly .19–.36 before global brightness; saturated palette. | Real ambient endpoints/edge yield nonblack RGB565 through renderer helper. | Confirm entire network visible. |
| Operational links invisible | Links exist and IDs resolve, but 11–18px spacing sits inside 9–14px halos drawn afterward; links also expired after 18s while entities stayed active. | 38–45px spacing, .85 link energy, entity-lifetime links; operational lines and packets drawn after nodes. | All tool categories tested for same-layer endpoints and nonblack rendered link data. | Confirm connections throughout long running tools and nested agents. |
| No particles | Initial particle count explicitly zero; renderer excludes all non-oneShot and nonoperational packets. | Eight ambient loops, twelve remaining shared slots for operational one-shots; renderer resolves both layers. | Initial particles/reference checks, invalidated-edge cleanup, native movement tests. | Confirm smooth packets on both layers, distinguish from stars. |
| Only blue nodes / other colors unclear | Tool mapping mismatched expected colors; pulse overwrites persistent entity hue, later starts recolor parent blue. Effects last .9s; complete fixture bursts further shorten observation. | Explicit category mapping; transient colors remain in effect records, entity colors persist. Prompt/completion effects 2.8s. Nested agents magenta. | Category RGB assertions, transient effect checks and lifecycle tests. | Determine perceptual distinction on LCD; software does not establish cause of every observed missing event. |

Every createNode path checks its parent, allocates a layer-tagged node, creates an edge atomically (rolls back node on failure), and emits a packet. Session roots have no parent or edge. Each render edge resolves IDs and checks both endpoint layers. Missing references/capacity rejection remain possible inputs, with debug evidence rather than assumed acceptance.

## Event verification matrix

Use this common v1 envelope, unique event_id/seq for every line, and the fields in the table: `{"v":1,"seq":1,"event_id":"e1","agent":"test","session":"s1","event":"session_start","timestamp":0}`. Each following row changes event and adds the listed fields; start the session and agent before tools. Completion rows consume their entity; restart with fresh IDs before testing failure alternatives.

| Event | Example fields beyond envelope | Expected result / graph action | Color / energy effect | Automated result |
|---|---|---|---|---|
| session_start | none | accept; primary operational root | cyan, energy 1, birth pulse | PASS native lifecycle |
| agent_start | `"agent_id":"a1"` | accept; child node, parent edge, packet | blue, energy .92 | PASS native lifecycle |
| prompt_received | `"agent_id":"a1"` | accept; no new node | violet transient pulse, energy .78; persistent blue preserved | PASS native event tests |
| tool_start | `"agent_id":"a1","tool_id":"t1","tool":"read"` | accept; tool child, edge, packet | read blue; search cyan; write/edit orange; shell yellow; other violet; energy 1 | PASS six category/link/RGB565 checks |
| tool_complete | `"agent_id":"a1","tool_id":"t1"` | accept; fade tool | white transient, energy .72 | PASS native event tests |
| tool_error | same IDs | accept; fade tool | red transient, energy 1 | PASS native event tests |
| agent_complete | `"agent_id":"a1"` | accept; fade agent and tools | white transient, energy .72 | PASS native effect/fade checks |
| agent_error | `"agent_id":"a1"` | accept; fade agent and tools | red transient, energy 1 | PASS native effect/fade checks |
| session_complete | none | accept; cascade session fade | white transient, energy .52 | PASS native lifecycle/fade checks |

Nested `agent_start` with `"agent_id":"a2","parent_id":"a1"` creates a magenta child, same-layer edge and packet (native regression assertion). Colors are held directly on graph entities and semantic effects; physics does not overwrite colors. RGB565 scales channels without palette replacement. Tests exercise shared renderer data helpers, not physical panel perception or a full raster screenshot.

## Owner retest

Manually upload SERIAL-debug only when desired, then run:

```sh
python3 tools/event_simulator.py --port /dev/cu.usbmodemXXXX --mode scenario --scenario visual-validation
```

This scenario waits for ambient idle and uses exactly four seconds between transitions. It covers session/agent creation, prompt, every tool category, tool success/error, nested agent failure/completion, root completion and session completion. Each outgoing summary prints event and tool category. Observe expected results in the matrix; host writes are not firmware acknowledgements.

Debug overlay includes received event, last accepted type (0=session_start, 1=prompt_received, 2=agent_start, 3=tool_start, 4=tool_complete, 5=tool_error, 6=agent_complete, 7=agent_error, 8=session_complete), rejection, accepted totals per type, ambient/operational nodes/links/packets, capacity drops, sprite status and last applied semantic RGB. It can obscure the artwork: repeat the same scenario on SERIAL without overlay for final appearance review. No protocol-v1 serial responses are added.

Runtime storage stays fixed: eight ambient packets share the twenty-slot pool with operational packets; excess operational particle requests may be dropped under bursts. Graph partitions, fixed effects, nonblocking physics and checked sprite fallback remain. No upload or physical success is claimed.

## Recovery build and test results

All three native suites passed (EventEngine, graph/physics including ten simulated minutes, SerialProtocol). All seven Python simulator tests passed, including full supported event/category coverage in the review scenario. Native checks exercise the shared RGB565 conversion and connection/particle data used by the renderer; no panel screenshot or physical perception is tested.

| Environment | Static RAM | Flash |
|---|---:|---:|
| DEMO | 72,556 | 532,099 |
| SERIAL | 72,556 | 538,635 |
| SERIAL-debug | 72,556 | 539,671 |
| Display diagnostic | 72,556 | 523,243 |

All four PlatformIO builds succeeded on the final source. Optional RGB565 sprite storage remains 153,600 runtime bytes behind the existing reserve/allocation checks. No upload occurred.

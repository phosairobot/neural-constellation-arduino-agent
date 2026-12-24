# M05 galaxy placement recovery

> Owner approval, 2026-12-24: `abda943` is the physically approved visual and external-event baseline. M04 and M05 are COMPLETED. Approved USB serial processing, ambient/operational separation, semantic colors, dynamic composition, node placement/separation, connections/particles, extended persistence and slow fading. Earlier pending/failed review notes below are historical. Frame cadence, render/physics cost, sprite allocation, quantitative flicker and burst/reconnect throughput remain unmeasured. M06 is explicitly authorized; M07 is not.


Owner review after `195759e` reported two almost coincident blue-white spheres, no recognizable new clusters and little color variety. M05 remains open for owner hardware approval. The supplied SVG is a composition reference: distributed colored focal stars, smaller satellites, connected branches and a quiet ambient background. It is not a measured LCD capture or a requirement to enlarge every halo.

## Findings and changes

| Investigated path | Evidence | Correction / limit |
|---|---|---|
| Rejection, correlation, capacity | The reproducible two-session host workload accepts all twelve starts with zero capacity drops on both `195759e` and the corrected code. Parent IDs and tool categories resolve. This does not prove which events the owner's board accepted. | Retain strict protocol validation, bounded capacities and deduplication. Use debug live counts, last accepted enum, assigned RGB and capacity counts to diagnose the board. |
| Cluster identity | Session placement used `sessionCount()`. After three sessions start and the first completes, the next root reuses the third active session's cluster. Anchors also had no positional force keeping roots near their initial locations. | Select the first anchor slot unused by live sessions, using actual graph cluster IDs. Four screen-distributed anchor locations; a retained trace is treated as occupied geometry during placement. Never move an existing cluster on insertion. |
| Spawn collisions | ID-hashed angle/radius was unchecked against neighbors, halos and display bounds. Different siblings could occupy adjacent directions, with stars less than their halo diameter apart. | Shared role-aware layout searches sixteen angular directions and five radius rings starting at 25px in 10px steps. Prefer the first valid clear direction, normally 25–45px; crowded scenes can expand or use a bounded screen-grid fallback. Bound halos inside the panel. Consider both active and historical nodes. |
| Collapse under physics | Common cluster attraction .10 pulls all members toward a centroid. Repulsion stops at 16px with strength 4.2, below combined halo radii. There was no fixed home position. | Preserve ambient physics; operational nodes use a soft home tether (.55), weaker spring (.18), stronger halo-aware repulsion (24), and increased damping (2.4). Completed traces remain fixed obstacles. Motion remains capped and timestep bounded. |
| Focal hierarchy | Session was the largest PRIMARY node; main agent was a blue SECONDARY. Session cyan plus blue agent/read tool could read as similar overlapping luminous objects. | Session is now a small cyan SESSION marker (core2/glow8); main agent is a violet PRIMARY (core3/glow14), nested agent magenta SECONDARY (core3/glow11), tool core2/glow9. Maximum glow radius stays14. |
| Color propagation | SerialProtocol maps exact read/search/write/edit/shell/other strings. Persistent graph colors already survive physics and completion after earlier recovery. Core whitening is only18%; no permanent blue/white palette overwrite was found in `195759e`. White completion effects could nevertheless draw a white halo over colored node halos temporarily. | Keep color in the entire saturated inner/outer halo; share saturation preparation with native tests. Completion is a white expanding ring without painting a white halo over the entity; entity hue persists during memory. Root agent violet also matches prompt activity. |

A native before/after comparison creates two sessions, each with a main agent and four tools, then simulates sixty seconds at 30Hz:

| Version | Accepted / drops | Nodes | Initial minimum center distance | After 60s |
|---|---:|---:|---:|---:|
| `195759e` | 12 / 0 | 12 | 12.22px | 10.08px |
| Corrected layout | 12 / 0 | 12 | 24.75px | 24.15px |

This is host simulation evidence for geometry, not an MCU timing or physical visibility result. In a fully occupied display, the fallback chooses the largest available clearance; perfect halo separation for every possible 40-node topology cannot be guaranteed. Historical reclamation remains oldest-completed-first. Capacities do not grow.

## Scenario and owner review

After manually installing a SERIAL firmware build if desired, run from the project root (replace the port with the board's actual CDC port):

```sh
python3 tools/event_simulator.py --port /dev/cu.usbmodemXXXX --mode scenario --scenario galaxy-validation
```

The scenario holds ambient-only for six seconds and uses four seconds between transitions. It starts session1 and a violet focal agent; adds read blue, search cyan, write orange and shell yellow satellites; adds a magenta subagent; starts session2 concurrently with a separate main agent and edit tool; completes a tool; reports a red terminal error and resumes with a violet prompt plus an orange write branch; then completes tools, agents and sessions in stages. Both sessions are alive before either completes. Each write prints its protocol event, category and expected color/graph action. Writes are not firmware acknowledgements.

SERIAL-debug reports live sessions/agents/tools, occupied operational anchor/cluster IDs (including retained history), operational nodes/links, minimum center separation in pixels, last accepted event (existing enum order), last assigned persistent RGB and capacity drops. The overlay can obscure artwork: use it for event evidence and then repeat with SERIAL for final visual review. The RGB field shows assignment, while temporary prompt/error/completion colors remain effects. Normal builds emit no diagnostics or serial responses.

Confirm two readable distributed groups; visible colored inner halos and connections; magenta branching; moving packets; unchanged ambient visibility; preserved semantic traces during the existing 30-second memory and slow fade. Allow at least 55 seconds after final completion for ordinary cleanup, or longer where retained children extend parents. Review frame cadence and sprite status at higher density before considering a capacity increase.

## Storage and tests

Each node gains one two-float home position: 72 × 8 = 576 bytes of bounded graph storage. Node/link/particle/effect capacities, sprite size and allocation checks remain unchanged. Candidate search is fixed work, at most80 angular candidates plus165 grid candidates, each scanning at most72 slots; no recurring allocation or blocking wait. Normal physics remains 30Hz with bounded catch-up. The debug minimum-distance scan is bounded and exists only in the opt-in overlay path.

Regression tests cover distinct live anchor allocation after out-of-order session completion, two-session insertion and sixty-second separation, halo-safe panel bounds, correct parent links, category colors through wire parsing → EventEngine → graph → physics → renderer saturation/RGB565 preparation, and persistent color after completion. Existing rapid-lifecycle pressure and fade tests remain required. Python scenario tests assert two concurrent session lifetimes and all requested categories. Tests do not rasterize the physical LCD.

## Galaxy validation results

All three native suites and all seven Python tests PASS. New checks cover unique anchors after out-of-order completion, stable two-session separation and panel bounds, full protocol-category to shared render preparation, preserved completion colors and concurrent-session scenario ordering. Existing ten-minute physics, visual-memory timing and eighty rapid-tool pressure tests still pass.

| Firmware | Static RAM | Flash |
|---|---:|---:|
| DEMO | 73,708 | 534,227 |
| SERIAL | 73,708 | 540,811 |
| SERIAL-debug | 73,708 | 542,059 |
| Display diagnostic | 73,708 | 523,515 |

All four final builds PASS. Static RAM increases by576 bytes; graph capacities and the optional153,600-byte runtime sprite are unchanged. No upload or physical success is claimed. Next action: owner galaxy-validation review of multicolored distributed clusters, with debug evidence as needed and measured cadence at higher density. M05 remains open.

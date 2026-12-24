# Operational visual memory (M04/M05)

> Current M07 correction (2026-12-24): capacity reclamation now protects all accepted births for3s; younger completed traces are not reclaimable. Counts/limits and candidate physical review are in [EVENT_VISUAL_COVERAGE.md](EVENT_VISUAL_COVERAGE.md). Existing timings/colors/capacities are preserved; no upload.

> Owner approval, 2026-12-24: `abda943` is the physically approved visual and external-event baseline. M04 and M05 are COMPLETED. Approved USB serial processing, ambient/operational separation, semantic colors, dynamic composition, node placement/separation, connections/particles, extended persistence and slow fading. Earlier pending/failed review notes below are historical. Frame cadence, render/physics cost, sprite allocation, quantitative flicker and burst/reconnect throughput remain unmeasured. M06 is explicitly authorized; M07 is not.


> 2026-12-24 galaxy recovery: owner review of `195759e` found overlapping blue-white spheres and poor cluster/color distinction. Added collision-aware spatial hierarchy, unique live anchor slots, operational home forces, and `galaxy-validation`. See [findings and retest](GALAXY_VALIDATION.md). M05 remains open for physical approval; no M06 or upload.


These defaults are physically tunable in `VisualConfig.h`. M05 remains open for owner hardware review; no M06 work or firmware upload is included.

| Setting | Default |
|---|---:|
| Birth | 1.5 s |
| Minimum activity presentation since birth | 3 s |
| Completion pulse | 1 s |
| Post-completion memory | 30 s |
| Tool/agent node and incident connection fade | 15 s |
| Session fade | 20 s |
| Memory brightness relative to active | 60% |

Active graph entities have no expiry. Completion immediately frees the EventEngine entity slot and preserves graph ID, semantic color, geometry, parent and connections. The graph independently finishes birth and the minimum three-second activity presentation. It then smoothly transitions from active to 60% brightness over one second, holds memory for thirty seconds and applies `1-smoothstep(t)` over the fade duration. Completion's white pulse is a separate one-second effect; error effects remain red. Fast tools therefore retain their category color and visible node even when start and completion arrive in the same polling pass. Event handling never sleeps or delays completion bookkeeping.

The pulse effect starts when completion is received; any remaining minimum activity presentation delays the brightness transition and memory timer, not the event. For an entity already visible for three seconds, retention after completion is 46 seconds for agents/tools or 51 seconds for sessions. An immediate completion can add the remaining three seconds. Parent nodes are retained at least as bright as retained children so links do not vanish ahead of their children; this can extend a parent's lifetime. Natural deletion waits until children have gone. Parent chains are bounded by graph capacity, and propagation stops early when no opacity changes remain.

Nodes and halos use the same opacity envelope. Incident connections use the minimum endpoint opacity through the shared renderer helper. Geometry is not shrunk on completion; semantic colors are not replaced with the completion hue. The existing radial glow algorithm, palette, display configuration and ambient lifecycle are preserved. Existing one-shot operational particles can finish along retained links; emissions to completed destinations are rejected. There was already no continuous operational emission loop, and none is added. Ambient looping packets remain independent.

## Capacity and performance assessment

Capacities remain 32 ambient nodes / 40 operational nodes, 24 ambient / 46 operational connections, 20 particles and eight transient effects. EventEngine still permits 4 live sessions, 12 live agents and 16 live tools. At peak live population, only eight operational slots remain for history. About 46 seconds of tool history can fill those eight slots at roughly one completion every six seconds. With just one session and agent active there are 38 tool-history slots (about one completion every 1.2 seconds). These estimates exclude startup/parent lifetime extensions and are not throughput guarantees. The current capacity supports live entities plus bounded history, but cannot guarantee the entire configured retention under sustained high activity.

Before rejecting a new operational node, reclaim the oldest completed trace that is at least three seconds old (largest completion age; lowest graph ID breaks a tie). Never reclaim a graph entity whose completion age is negative, which identifies active activity. Capacity pressure is the explicit exception to full historical retention: reclaiming a historical parent removes its incident links and reparents children to its surviving parent, preserving active node IDs. Referencing particles safely deactivate when their old link disappears. No active entity is evicted to preserve history. If all slots are active or younger than the minimum lifetime, reject safely and count the capacity/protection reason. The event-created graph is a parent forest, with at most 39 parent links in 40 node slots, below the 46-link reserve. Ambient capacity is unaffected.

Two floats per graph node add 576 bytes of bounded storage (72 × 8). Arrays and maximum render population do not grow. Longer persistence can keep more of the existing 40 operational slots occupied, so average render cost and density may rise even though maximum capacity is unchanged. The bounded parent-envelope propagation adds scans with an early stop; worst-case depth is bounded by 72 nodes. Existing ten-minute native physics stability remains a host check. Actual MCU frame cadence, sprite allocation and perceived density need owner review. Increasing capacity is deferred until that evidence exists; the optional sprite remains 153,600 runtime bytes behind its existing allocation checks.

## Regression and owner review

Native tests cover exact birth/minimum/transition/memory/mid-fade/end timings, same-frame tool completion, retained parent links, rejected new emission after completion, parent survival while children remain, deterministic historical eviction, active-child safety, full-active rejection, and eighty rapid tool lifecycles without history blocking new activity. Existing protocol, graph/physics and Python tests remain required.

For physical review, manually upload SERIAL when desired, run the existing four-second `visual-validation` scenario, and observe retained semantic traces. Allow at least 55 seconds after final completion for ordinary expiry, longer if child dependencies extend it. Use SERIAL-debug to distinguish accepted events and capacity from appearance, then repeat without its overlay. Review smooth brightness decay, preserved connections and particle completion. Builds and native tests do not establish physical validation.

## Lifecycle validation results

All three native suites and all seven Python tests passed. The EventEngine suite adds exact timing/fade assertions, retained links, parent dependency survival, deterministic oldest-history reclamation, active-child preservation, full-active rejection, and eighty rapid tool cycles. All four final PlatformIO builds passed:

| Environment | Static RAM | Flash |
|---|---:|---:|
| DEMO | 73,132 | 533,087 |
| SERIAL | 73,132 | 539,611 |
| SERIAL-debug | 73,132 | 540,695 |
| Display diagnostic | 73,132 | 523,503 |

Static RAM increases by 576 bytes from the regression recovery baseline. The optional sprite remains separate runtime storage. No upload or physical validation occurred. Next task: owner persistence/fade review and measured frame cadence under a full history population; M05 stays open.

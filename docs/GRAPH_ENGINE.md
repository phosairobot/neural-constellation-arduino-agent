# Graph engine and physics

> 2026-12-24 galaxy recovery: owner review of `195759e` found overlapping blue-white spheres and poor cluster/color distinction. Added collision-aware spatial hierarchy, unique live anchor slots, operational home forces, and `galaxy-validation`. See [findings and retest](GALAXY_VALIDATION.md). M05 remains open for physical approval; no M06 or upload.


> 2026-12-24 lifecycle update: operational entities now retain completed visual memory with configurable 1.5s birth, 3s minimum activity, 1s completion pulse, 30s memory at 60% brightness and 15s fade (sessions 20s). Historical traces are reclaimed oldest-first before rejecting active work. See [visual lifecycle](VISUAL_LIFECYCLE.md) for precise timing, capacity analysis and hardware retest. M05 remains open; M06 is not started.


## Ownership and limits

`ConstellationEngine` orchestrates three independent bounded components:

- `GraphEngine` owns 35 node slots and 70 connection slots.
- `PhysicsEngine` advances the graph at a fixed 30 Hz.
- `ConstellationEngine` owns 20 fixed particle slots and the demo's sparse lifecycle operations.

The initial picture contains 27 nodes, 20 persistent connections and 12 particles. The demonstration caps active nodes at 29 so slow growth does not crowd the approved M02 composition. No frame-loop heap allocation is used.

## Stable identity and lifecycle

Nodes and connections receive monotonic nonzero 32-bit IDs. A storage slot may be reused after removal, but its old ID is not reused during ordinary operation. Callers must resolve IDs through `findNode` and `findConnection`; IDs are never array indexes.

`addNode` validates finite position, velocity, radius and energy values. It can start fully visible for the seeded scene or at zero opacity for gradual fade-in. `beginRemoveNode` marks a node as retiring, immediately removes its incident links, and fades its opacity over the requested duration. Children are reparented to the removed node's parent. Slots become reusable after fade-out completes.

Connections reject missing endpoints, self-links, duplicates and invalid energy. A positive lifetime makes a connection temporary. Temporary links fade in, remain visible, then fade out before expiry. Expired and explicitly removed links become inactive; particles that reference them by connection ID are safely deactivated on the next fixed update.

Clusters use bounded byte IDs. Parent relationships require an existing node in the same cluster, reject cycles, and are cleared or reparented safely when a parent is removed. Background stars use `kNoClusterId`.

## Physics update

`RenderEngine::update` calls `ConstellationEngine::update` on every main-loop pass, before checking the render frame schedule. The accumulator executes steps at `1/30 s`, independently of the 40 ms draw interval. Catch-up is bounded to four steps in one call; whole excess steps are dropped and counted so a long pause cannot create a physics backlog.

Each fixed step applies:

- Spring attraction on active graph connections, using their creation distance as rest length.
- Short-range pair repulsion within 16 pixels.
- Weak attraction toward the centroid of each non-background cluster.
- Soft boundary acceleration within a 20 pixel margin, followed by a hard safety clamp to the canvas.
- Exponential velocity damping, a bounded 8 px/s speed, and energy recovery toward each node's base energy.
- Node fade-in/fade-out and temporary-connection expiry.

Pair forces use fixed scratch arrays sized to the node capacity. Work is bounded by the 35-node and 70-edge capacities. The demonstration periodically adds one low-energy child node and temporary parent link, then fades that child out on a later operation. It does not change the renderer's M02 role-based primary, secondary and background sizes.

## Native verification

Run the host tests with the command in `test/README`. The harness checks node/connection capacity, stable IDs on slot reuse, invalid endpoints and parents, cycle rejection, parent reparenting, incident-link cleanup, temporary-link fade/expiry, particle invalidation, bounded catch-up, deterministic replay, and ten simulated minutes of finite, bounded motion.

Native stability does not validate ESP32 timing, display flicker, sprite allocation or the physical appearance of dynamic motion. Use the M03 checklist in `docs/HARDWARE.md` after an owner-authorized manual upload.

## M07 rapid-event accounting update

GraphOperationStats counts operational node/link creation, completion, oldest-history reclamation and capacity/protected-lifetime rejection. completedNodeCount includes retained completed nodes through minimum presentation, memory and fade. A completed node with age<3s cannot be reclaimed; active nodes remain protected. No node/link/particle arrays were enlarged. Parent/particle reference safety and ambient independence are preserved. See EVENT_VISUAL_COVERAGE.md for saturation measurements and the pending hardware/performance boundary.

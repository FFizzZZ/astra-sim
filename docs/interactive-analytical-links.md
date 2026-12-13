# Interactive analytical control and endpoint links

Interactive clients may use `pass_at <deadline>` to register a wakeup at an
absolute simulator timestamp. A future deadline schedules one no-op event;
repeated registration of the same pending deadline does not duplicate it.
`pass -2` requests a rescan at the current timestamp before the queue advances.
Ordinary pass commands retain the existing idle advancement behavior.

Both analytical frontends share this control helper. No model or serving role
is interpreted, and Workload and hardware resources retain their existing logic.

The congestion-unaware network YAML may also include physical endpoint links:

```yaml
endpoint_links:
    rank_nodes: [0, 0, 1, 1]
    local:
        - {bandwidth: 128, latency: 500}
        - {bandwidth: 64, latency: 1000}
    remote: {bandwidth: 40, latency: 3000}
```

`rank_nodes` maps every rank to an index in `local`. Same-node transfers select
that node's link; cross-node transfers select `remote`. Bandwidth is GiB/s and
latency is ns. Values must be finite, bandwidth positive and latency nonnegative.
The helper delegates transfer time to the native FullyConnected implementation.
Without this optional mapping, existing topology and collective-link selection
remain unchanged.

Directed overrides and ordered physical paths are optional:

```yaml
endpoint_links:
    rank_nodes: [0, 0, 1, 1]
    rank_devices: [0, 1, 2, 3]
    local:
        - {bandwidth: 128, latency: 500}
        - {bandwidth: 64, latency: 1000}
    remote: {bandwidth: 40, latency: 3000}
    resources: {pcie0: 50, pcie1: 50, shared_nic: 40}
    resource_latencies: {pcie0: 100, pcie1: 100, shared_nic: 500}
    pairs:
        - {src: 0, dst: 2, bandwidth: 40, latency: 3000, path: [pcie0, shared_nic]}
        - {src: 1, dst: 3, bandwidth: 40, latency: 3000, path: [pcie1, shared_nic]}
```

These values are illustrative. Exact directed pairs take precedence over
physical device aliases and local/remote defaults. Aliases must remain on the
same node and refer to canonical device ranks. Path IDs must be unique and
refer to declared finite positive capacities in GiB/s. Resource propagation
latencies are nonnegative ns; omitted values are zero. Pair latency is an
additional fixed startup cost charged once per message.

PhysicalPaths partitions payloads into 4 KiB chunks. Each segment uses one
shared congestion-aware Link object, whose native busy/pending state owns
serialization and propagation events. Independent resources run concurrently;
conflicting chunks wait. Path transfers use optional round-robin message
arbitration, while ordinary native Links retain FIFO by default.
`PendingChunks` owns queue selection in one separate file. Link only enqueues,
dequeues and marks transmission starts; its original event lifecycle is unchanged.
FIFO callers allocate no per-flow queues.

Native hop callbacks advance chunks. The existing message arrival callback
fires once when every chunk completes. A Link releases its capacity before
propagation ends. No GPU rank, Workload operation, active-flow redistribution
or future-event cancellation is introduced by this adapter. Direct sends
without explicit paths retain congestion-unaware timing.

Build both analytical targets from the repository root:

```bash
bash build/astra_analytical/build.sh -t all
```

Frontend clients must rebuild the backend before using these inputs. Serving
accuracy and request lifecycle are client-side validation concerns, distinct
from native link timing and queue advancement.

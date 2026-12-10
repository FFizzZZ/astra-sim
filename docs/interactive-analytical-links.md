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
remain unchanged. This does not add shared-NIC scheduling or congestion modeling.

Build both analytical targets from the repository root:

```bash
bash build/astra_analytical/build.sh -t all
```

Frontend clients must rebuild the backend before using these inputs. Serving
accuracy and request lifecycle are client-side validation concerns, distinct
from native link timing and queue advancement.

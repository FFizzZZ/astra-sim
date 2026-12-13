# ASTRA-sim 2.0
[ASTRA-sim](https://astra-sim.github.io/) is a distributed machine learning system simulator developed by Intel, Meta, and Georgia Tech. It enables the systematic study of challenges in modern deep learning systems, allowing for the exploration of bottlenecks and the development of efficient methodologies for large DNN models across diverse future platforms.

The previous version, ASTRA-sim 1.0, is available in the `ASTRA-sim-1.0` [branch](https://github.com/astra-sim/astra-sim/tree/ASTRA-sim-1.0).

Here is a concise visual summary of our simulator:
![alt text](https://github.com/astra-sim/astra-sim/blob/master/docs/images/astrasim_overview_codesign.png)

For a comprehensive understanding of the tool, and to gain insights into its capabilities, please visit our [website](https://astra-sim.github.io/).

For information on how to use ASTRA-sim, please visit our [Wiki](https://astra-sim.github.io/astra-sim-docs/index.html).

ASTRA-sim accepts Chakra Execution Traces as workload-layer inputs. For details, please visit [Chakra Github](https://github.com/mlcommons/chakra).

We appreciate your interest and support in ASTRA-sim!

## LLMServingSim collective scopes

In this fork, collectives described by Chakra's `involved_dim` attribute use
independent stream-tag counters for each dimension scope. A TP-only operation
does not advance an EP operation's sequence, so an idle DP member can omit its
logits gather without breaking the next shared EP wave. Counters persist across
batch graphs, overlapping scopes have distinct tags, and namespace exhaustion
fails explicitly rather than wrapping. Source/destination ranks distinguish
disjoint groups. Explicit communicator handling and timing models are unchanged.

Rebuild this backend when updating LLMServingSim's idle-head execution contract;
an older binary's global counter is not compatible with that omission.

## LLMServingSim iteration completion

LLMServingSim uses the first rank of each instance to admit work and the last
rank to report instance completion. The analytical frontends delay that tail
report until every rank in the instance has completed the same workload
iteration. A managed rank already executing a later iteration counts as having
completed the target, so pipeline overlap is preserved while an imbalanced TP
rank can no longer be hidden by faster boundary ranks.

## LLMServingSim PIM channel queues

LLMServingSim's remote memory has one device per node, each with
`pim-channels` PIM channels. The analytical memory backend keeps one FIFO queue
per (device, channel) pair, so PIM requests on different nodes never share a
queue. A request for a device or channel the configuration does not have stops
the simulation with an error. The backend's
`extern/memory_backend/analytical/tests/run_tests.sh` tests the queues.

## Physical endpoint links

Optional physical endpoint links support directed rank overrides and explicit
shared bandwidth capacities, independently of model or serving roles. See
[`docs/interactive-analytical-links.md`](docs/interactive-analytical-links.md).
Direct links retain native timing; ordered resource paths use native
congestion-aware Link/Chunk queues without changing Workload or GPU resources.
Pending queue policy is isolated in `PendingChunks`; the default remains FIFO.

## Logical collective links

The congestion-unaware analytical frontend accepts an optional
`collective_networks` mapping in its network YAML. Supported keys are
`all_reduce`, `all_gather` and `reduce_scatter`; each value names another network
YAML, resolved relative to the containing file unless absolute. Override files
must retain the base topology and rank dimensions, and use finite positive
bandwidths and finite nonnegative latencies. The selected operation must use
`ring` or `oneRing` in the system configuration.

Each stream retains its original collective type so AllReduce's internal
scatter/gather phases use the AllReduce link. Only the network delay function
is selected: message sizes, rank groups and local reduction costs are unchanged.
Missing operations and point-to-point traffic use the common network. This is
an effective analytical link model, not NCCL channel or grouped-launch emulation.

## Expert-region trace dependencies

The bundled Chakra converter preserves the dependency chain across every
collective on an expert marker. LLMServingSim's native MoE components rely on
that ordering between routing, dispatch, experts, combine and finalization.
Update and reinstall the converter together with the frontend; the logical
collectives remain analytical tasks, not a model of NCCL grouped kernel launches.

## Interactive frontend control and physical links

The analytical frontends share explicit `pass_at` deadlines and same-time
rescans for interactive graph submission. The congestion-unaware frontend also
accepts optional endpoint placement and per-node local/cross-node links,
using its native FullyConnected timing. These helpers remain independent of
serving models and preserve the existing defaults when unused.

See [interactive control and endpoint links](docs/interactive-analytical-links.md)
for the input schema and [analytical frontend layout](astra-sim/network_frontend/analytical/README.md)
for the implementation boundary.

## Contact Us

For any questions about using ASTRA-sim, you can email the ASTRA-sim User Mailing List: astrasim-users@googlegroups.com

To join the mailing list, please fill out the following form: https://forms.gle/18KVS99SG3k9CGXm6

# Repository guidelines

Keep interactive frontend control and endpoint-link selection generic. Model,
request, connector and serving-role behavior belongs in the frontend client.
Preserve event advancement and native network selection when optional inputs
are absent. Do not change Workload or hardware resources for these adapters.
Keep physical paths and message completion in the common transport adapter.
Native congestion-aware Links own occupancy and serialization/propagation.
Keep optional queue arbitration in PendingChunks and retain FIFO as the default.
Do not add queue selection branches to Link transmission events, flow-rate
redistribution or future-event cancellation for these paths.

Build both analytical targets with `bash build/astra_analytical/build.sh -t all`.
Document protocol or input-schema changes in README.md, CHANGELOG.md and
`docs/interactive-analytical-links.md`. Keep commits focused and signed off;
do not add tool attribution trailers or temporary measurement artifacts.

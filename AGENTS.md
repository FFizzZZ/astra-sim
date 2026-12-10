# Repository guidelines

Keep interactive frontend control and endpoint-link selection generic. Model,
request, connector and serving-role behavior belongs in the frontend client.
Preserve event advancement and native network selection when optional inputs
are absent. Do not change Workload or hardware resources for these adapters.

Build both analytical targets with `bash build/astra_analytical/build.sh -t all`.
Document protocol or input-schema changes in README.md, CHANGELOG.md and
`docs/interactive-analytical-links.md`. Keep commits focused and signed off;
do not add tool attribution trailers or temporary measurement artifacts.

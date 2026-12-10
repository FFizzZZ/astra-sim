# Analytical frontend adapters

Both analytical entry points use `include/common/FrontendControl.hh` for
interactive deadlines and same-time rescans. The helper owns event advancement;
backend main files retain graph loading and rank completion reporting.

The congestion-unaware API optionally uses `EndpointLinks.hh` to select a
native FullyConnected link by physical endpoint node. It retains the existing
network and collective overrides when no endpoint map is configured.

These helpers interpret no serving roles, model shapes or request lifecycle.
See [the input guide](../../../docs/interactive-analytical-links.md).

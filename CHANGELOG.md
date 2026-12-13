# Changelog

## Unreleased

### Added

- Directed endpoint links and ordered physical resource paths, using native
  congestion-aware Link/Chunk transmission and optional message arbitration.
  Pending chunk selection stays separate from the native transmission lifecycle.

- Shared interactive analytical frontend deadlines and same-time rescans.
- Optional physical endpoint placement with per-node local and cross-node
  links using native congestion-unaware FullyConnected timing.

Existing event advancement and network selection remain the defaults when
these inputs are absent. See [the input guide](docs/interactive-analytical-links.md).

# Historical components

The registry loader excludes this directory. The original component definitions are under `machine/`. The `history/` directory preserves the original lab screens, generated reference pages and machine tests as inert text. Their original comparison fixtures live in `contracts/fixtures/archive/components/`.

To reuse a design, review its dependencies and machine assumptions first. Give the active implementation its own tests and regenerate the registry, screen compiler and comparison fixtures. Moving a file into the active tree alone does not update the packaged registry.

# Smoothie Control UI authoring manual

Real Jekyll 3.10.0 source: Markdown pages, Liquid layout, grouped navigation, local CSS/JS, figures, screenshots and downloadable packages. This mirrors the supplied reference manual's information structure while keeping Smoothie-specific prose and assets. The user explicitly requested Jekyll/GitHub-Pages structure, so this site intentionally uses normal shared site assets rather than standalone historical HTML reports.

Source generators (no runtime compilation):

```sh
python3 docs/ui-manual/scripts/generate_diagrams.py
python3 docs/ui-manual/scripts/generate_infographics.py
python3 docs/ui-manual/scripts/generate_reference.py
python3 docs/ui-manual/scripts/build_examples.py
```

Application/Jekyll builds and automated browser qualification use an isolated ni-build whole job through `scripts/qualify-remote.sh`; never compile locally under this workspace policy. The user service serves only the returned static `_site` output, on loopback port 4328. The reference documentation on 4327 and panel preview on 18474 remain separate.

The remote runner's `--infographics-only` mode builds Jekyll, decodes the learning packages and hand-written YAML fences, and checks the six visual-guide pages at desktop and 390 px. It captures all six SVGs at native resolution for label/geometry review, checks local links and keyboard image enlargement, and returns the static site. It deliberately does not rebuild or qualify the application runtime. The visual guides' source inventory and publication record are in `docs/implementation/09-manual-visual-guides.md`.

This manual documents schema 0.1 and ABI v1. Browser geometry is not physical-device emulation; examples issue no machine requests. See the task implementation handoff for exact qualification state and limitations.

After publishing the qualified remote `site` artifact as `docs/ui-manual/_site`, install the dedicated service:

```sh
mkdir -p ~/.config/systemd/user
install -m 0644 docs/ui-manual/service/smoothie-control-manual.service ~/.config/systemd/user/smoothie-control-manual.service
systemctl --user daemon-reload
systemctl --user enable --now smoothie-control-manual.service
```

Open **http://127.0.0.1:4328/**. The unit starts with the user session and restarts on failure; it does not build the site. Manage only this service with `systemctl --user restart smoothie-control-manual.service` or `systemctl --user status smoothie-control-manual.service`. URL example import permits precisely the panel preview origin on port 18474; other origins use folder import or their own deliberate server configuration. The source Gemfile pins Jekyll and the GFM parser; native build dependencies are extracted only inside the remote job.

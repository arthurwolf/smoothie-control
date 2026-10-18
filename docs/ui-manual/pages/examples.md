---
title: Complete example packages
section: Examples
description: Download, extract and import real packages with generated manifests.
permalink: /pages/examples/
---

## Start with a small package

Each download contains a complete manifest with actual byte lengths and SHA-256 digests. Extract the ZIP, then select the resulting folder in Setup → Package setup. The current browser folder loader does not import ZIPs directly. None of these examples includes a plugin or machine request.

| Package | Download | What to try |
| --- | --- | --- |
| Hello | [hello.zip]({{ '/assets/downloads/hello.zip' | relative_url }}) | Press Mark ready; a conditional label appears |
| Navigation | [navigation.zip]({{ '/assets/downloads/navigation.zip' | relative_url }}) | Prepare pushes a screen; Back restores Home |
| Local editor | [local-editor.zip]({{ '/assets/downloads/local-editor.zip' | relative_url }}) | Commit/cancel a numeric draft and inspect readback |
| Truthful status | [status.zip]({{ '/assets/downloads/status.zip' | relative_url }}) | Distinguish local target from unavailable observation |
| Settings and Wi-Fi | [settings.zip]({{ '/assets/downloads/settings.zip' | relative_url }}) | Brightness, sound and Wi-Fi controls that write host settings; watch the simulated connection |
| Component laboratory | [component-lab.zip]({{ '/assets/downloads/component-lab.zip' | relative_url }}) | Scroll through every built-in primitive; inspect icons and drafts |

## Import directly by URL

<div class="gallery">
<figure><img src="{{ '/assets/screenshots/example-hello.png' | relative_url }}" alt="The Hello package after Mark ready reveals the Ready label."><figcaption>Hello: a button changes screen-local state.</figcaption></figure>
<figure><img src="{{ '/assets/screenshots/example-navigation.png' | relative_url }}" alt="Workshop home restored after navigating to Prepare and pressing Back."><figcaption>Navigation: a retained parent restores its screen.</figcaption></figure>
<figure><img src="{{ '/assets/screenshots/example-local-editor.png' | relative_url }}" alt="The local temperature editor reads back the committed draft of 217 degrees Celsius."><figcaption>Editor: committed local data, not a heater command.</figcaption></figure>
<figure><img src="{{ '/assets/screenshots/example-status.png' | relative_url }}" alt="The local status example distinguishes authored local data from unavailable machine observation."><figcaption>Status: unavailable observation stays explicit.</figcaption></figure>
<figure><img src="{{ '/assets/screenshots/example-component-lab.png' | relative_url }}" alt="The component laboratory renders an icon, text and input controls in the real browser runtime."><figcaption>Laboratory: twelve built-in primitives in one package.</figcaption></figure>
</div>

These are actual headless Chromium captures of the compiled browser runtime importing the packages from this manual. Click or focus an image and press Enter to enlarge it. Values are illustrative; no machine connection was made.

With this manual served by the supplied loopback service, the example folder base URLs are:

```text
http://127.0.0.1:4328/examples/hello/
http://127.0.0.1:4328/examples/navigation/
http://127.0.0.1:4328/examples/local-editor/
http://127.0.0.1:4328/examples/status/
http://127.0.0.1:4328/examples/component-lab/
http://127.0.0.1:4328/examples/settings/
```

Paste one into Setup → Package setup → Load from a permitted web origin. The manual server permits readable responses specifically to the preview origin `http://127.0.0.1:18474`; it does not disable origin restrictions globally. Folder import remains available when using another preview origin.

## Read and change the files

The same sources are served under `examples/<name>/`. Open [Hello screen]({{ '/examples/hello/home.yaml' | relative_url }}) and [its manifest]({{ '/examples/hello/package.yaml' | relative_url }}) to inspect exact bytes. Change content, run the documented manifest generator and import a new candidate. The repository helper `scripts/build_examples.py` regenerates deterministic ZIPs from these sources.

## Settings and Wi-Fi example

The `settings` package has two screens. `home.yaml` writes `display.brightness` and `sound.enabled`; `wifi.yaml` writes `wifi.ssid`, `wifi.password` and `wifi.enabled`, sends the `network.scan` command and reads the `network` root. Every control commits with `set_setting` and there is no Save button. In the browser preview the host is simulated (PREVIEW-ONLY): settings are kept in the browser, and the connection follows a timed script. On a panel the same package would write `/sd/config.yaml`, in plain text for the Wi-Fi password. Read [Settings and config.yaml](../settings/) and [Network status and live data](../network-and-live/) first. This example has not been run on the physical panel.

## Larger demonstration

The [printer tour](../printer-tour/) describes the thirty-four-screen bundled package. It adds adaptive roots, four themes, explicit simulated job milestones and a coherent icon vocabulary. It is a useful reading example after the small packages; it remains illustrative local state rather than a real machine controller.

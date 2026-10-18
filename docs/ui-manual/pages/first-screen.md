---
title: "Your first screen"
section: "Tutorials"
description: "Try a working screen, press a button, then make it your own."
permalink: /pages/first-screen/
---

You will make a screen with a heading, a **Mark ready** button and a label that appears when you press it. The value lives in this screen; it does not send a command to a machine.

## Try the finished screen first

1. [Download the Hello package]({{ '/assets/downloads/hello.zip' | relative_url }}) and extract it.
2. Open the [browser preview](http://127.0.0.1:18474/). Open **Setup**, then **Package setup**.
3. Use **Choose directory** or the folder input to select the extracted folder containing `package.yaml` and `home.yaml`.
4. Wait for validation and activation, then press **Mark ready**. You should see **Ready** appear beneath the button.

<figure>
<img src="{{ '/assets/diagrams/first-screen-loop.svg' | relative_url }}" alt="Start with the extracted Hello package, import its folder in Package setup, then press Mark ready to reveal Ready. To change the screen, edit home.yaml, regenerate the manifest and import again.">
<figcaption>Your first authoring loop. This is an explanatory diagram; the screenshot below shows the actual browser renderer.</figcaption>
</figure>

<figure>
<img src="{{ '/assets/screenshots/example-hello.png' | relative_url }}" style="width:min(100%,390px);height:480px;object-fit:cover;object-position:top" alt="The Hello example in the browser renderer after pressing Mark ready, with the Ready label visible.">
<figcaption>The finished Hello screen after a button press. This inline view shows the top of the capture; click to enlarge the full image, including Package setup.</figcaption>
</figure>

If the package does not load, check that you extracted the ZIP and selected the folder containing the manifest. The folder picker needs the files inside the package, rather than the ZIP itself. The [troubleshooting guide](../troubleshooting/) explains validation errors.

## Make the screen your own

Open `home.yaml` in a text editor and change `Hello, workshop` to a heading of your choice. Save the file, regenerate its manifest with the helper below, and import the folder again. You should see your new heading. The manifest records each file's size and fingerprint, so you must regenerate it after editing a file.

The remaining steps show how to create the same package from scratch. If you started with the download, use its extracted folder instead of creating another one; change the helper's `root` path to that folder.

## Make a package folder from scratch

Create `hello-panel/` with `home.yaml`. A normal UTF-8 text editor is enough. Indent with spaces and quote the schema version.

```yaml
schema_version: "0.1"
id: hello
title: Hello panel
state_defaults: {ready: false}
root:
  id: root
  kind: container
  layout: {direction: column, padding: 16, gap: 12}
  children:
    - id: title
      kind: text
      text: Hello, workshop
      style: {text_role: title, foreground: accent}
    - id: explanation
      kind: text
      text: This button changes local state only.
    - id: ready
      kind: button
      text: Mark ready
      layout: {height: 48}
      events:
        activate:
          - {kind: set_state, scope: screen, key: ready, value: true}
    - id: result
      kind: text
      text: Ready
      visible_when: screen.ready == true
```

The `result` node is absent until the button changes `screen.ready`. An absent node takes no layout space. This screen starts no [timer](../timers-animation/) and makes no controller connection.

## Build the inventory

The host requires a `package.yaml` manifest with each file's **actual byte length and SHA-256 digest**. Do not paste an example digest. Save this Python authoring helper beside the package directory and run it after saving the screen:

```python
from pathlib import Path
import hashlib, json
root = Path("hello-panel")
files = []
for path in sorted(root.rglob("*")):
    if not path.is_file() or path.name == "package.yaml":
        continue
    data = path.read_bytes()
    name = path.relative_to(root).as_posix()
    media = "application/yaml" if name.endswith(".yaml") else "application/octet-stream"
    files.append({"path": name, "byte_length": len(data),
                  "sha256": hashlib.sha256(data).hexdigest(), "media_type": media})
manifest = {"schema_version": "0.1", "package_id": "workshop.hello",
            "package_version": "1.0.0", "entry_screen": "home.yaml", "files": files}
# A single-line JSON mapping is a supported YAML flow mapping.
(root / "package.yaml").write_text(json.dumps(manifest, separators=(",", ":")) + "\n")
```

Do not include the manifest in its own `files` inventory. Changing a byte in `home.yaml` requires a new digest. For image or sound files, use the correct media type; see [assets](../assets/).

## Import and activate

1. Open the local browser preview.
2. Open **Setup**, then **Package setup**.
3. Select the package folder using **Choose directory** or the folder input.
4. Wait for validation and activation. The current panel remains available while the candidate is inspected.
5. Press **Mark ready**. The Ready label should appear once.

A ZIP download is convenient for distribution, but the browser folder picker imports an extracted folder. It does not interpret arbitrary ZIP files.

## Change and retry

Change the heading, regenerate the manifest, and import again. If you see a digest or byte-length error, confirm the generator ran after the last edit and that the folder picker included every file. A failed candidate should not replace a verified active revision.

## Next experiment

Add a second button with `value: false` and the same state key. Then add a second screen using [navigation](../navigation/). Keep the first package free of machine intents while learning the format.

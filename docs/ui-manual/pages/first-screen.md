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

If the package does not load, check that you extracted the ZIP and selected the folder containing `package.yaml`. The folder picker needs the files inside the package, rather than the ZIP itself. The [troubleshooting guide](../troubleshooting/) explains validation errors.

## Make the screen your own

Open `home.yaml` in a text editor and change `Hello, workshop` to a heading of your choice. Save the file and import the folder again. You should see your new heading.

The remaining steps show how to create the same package from scratch. If you started with the download, use its extracted folder instead of creating another one.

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

## Write package.yaml

The package needs a `package.yaml` that holds metadata only. There is no file list and no byte lengths or hashes to generate. Save this beside `home.yaml`:

```yaml
schema_version: "0.1"
package_id: workshop.hello
package_version: "1.0.0"
entry_screen: home.yaml
```

Editing a file never requires touching `package.yaml`. An old `files:` list is ignored with a warning. The browser's **Package setup** imports a picked folder that has only this `package.yaml`; it gets the interface id `browser:<package>`. A folder that you copy to an SD card also needs an `interface.yaml` (whose `id` equals the folder name, under `data/screens/src/<folder>/`); see [packages](../packages/).

## Import and activate

1. Open the local browser preview.
2. Open **Setup**, then **Package setup**.
3. Select the package folder using **Choose directory** or the folder input.
4. The browser copies the folder into its storage and starts it. If it fails to start, the previous interface is restarted.
5. Press **Mark ready**. The Ready label should appear once.

A ZIP download is convenient for distribution, but the browser folder picker imports an extracted folder. It does not interpret arbitrary ZIP files.

## Change and retry

Change the heading and import again. If the screen fails to load, confirm that the folder picker included every file and that `package.yaml` is in the folder you picked. If the new package fails to start, the previous interface is restarted.

## Next experiment

Add a second button with `value: false` and the same state key. Then add a second screen using [navigation](../navigation/). Keep the first package free of machine intents while learning the format.

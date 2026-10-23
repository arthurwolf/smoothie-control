#!/usr/bin/env python3
"""Refresh the retained YAML metadata block; requires Python PyYAML, no network."""
import hashlib,json,pathlib,yaml
root=pathlib.Path(__file__).resolve().parent
source=root/'smoothieware-v2-config.yaml'
output=root/'refinement-settings-data.js'
marker='/* Metadata helpers: authored, retained by the generator. */'
existing=output.read_text() if output.exists() else ''
helpers=marker+existing.split(marker,1)[1] if marker in existing else ''
data=yaml.safe_load(source.read_text())
fields=('name','section','module','default','valid_values','units','description','defined_in','context')
records=[{k:v for k,v in setting.items() if k in fields} for module in data['modules'] for setting in module['settings']]
header='/* Generated from retained smoothieware-v2-config.yaml; run python3 refinement-settings-build.py. */\n'
header+='window.RefinementSettingsSource = '+json.dumps({'sha256':hashlib.sha256(source.read_bytes()).hexdigest(),'records':records},ensure_ascii=False,separators=(',',':'))+';\n'
output.write_text(header+helpers)
print(json.dumps({'type':'result','records':len(records),'output':str(output)}))

"""Enumerate authored routes, display configurations and declared parameter values."""
import argparse
import itertools
import json
from pathlib import Path
import re

import yaml

PROJECT = Path(__file__).resolve().parents[3]
EXAMPLES = PROJECT / "examples/interface-sets"


def displays():
    presets = (PROJECT / "web/src/display_presets.ts").read_text()
    pattern = r"id:'([^']+)'[^\n]*width:(\d+),height:(\d+),shape:'(rect|round)'"
    result = {key: (int(w), int(h), shape) for key, w, h, shape in re.findall(pattern, presets)}
    if not result:
        raise ValueError("No named display presets were found")
    return result


def packages():
    catalogue = json.loads((EXAMPLES / "catalogue.json").read_text())
    result = {entry["id"]: (EXAMPLES / entry["path"]).parent for entry in catalogue["interfaces"]}
    result["demo"] = PROJECT / catalogue["default_preserved"]
    result["shared"] = PROJECT / "examples/shared-screens"
    result["plugin-hello"] = PROJECT / "demos/plugin-hello"
    return result


def parameter_cases(screen, path):
    alias = screen.get("extensions", {}).get("smoothie-control:route-alias")
    if alias:
        return [alias.get("arguments", {})]
    parameters = screen.get("parameters", {})
    choices = [definition.get("values") for definition in parameters.values()]
    if any(not values for values in choices):
        raise ValueError(f"Missing explicit parameter samples for {path}")
    return [dict(zip(parameters, combination)) for combination in itertools.product(*choices)]


def cases(interface_filter=None, route_filter=None, preset_filter=None):
    sizes = displays()
    if preset_filter is not None:
        sizes = {preset_filter: sizes[preset_filter]}
    for interface, directory in packages().items():
        if interface_filter is not None and interface != interface_filter:
            continue
        if route_filter is None:
            paths = sorted(directory.rglob("*.yaml"))
        else:
            candidate = directory / route_filter
            paths = [candidate] if candidate.is_file() else []
        for path in paths:
            # Block YAML and compact JSON-form YAML carry the same screen mapping.
            screen = yaml.load(path.read_text(), Loader=yaml.CSafeLoader)
            if not (isinstance(screen, dict) and isinstance(screen.get("root"), dict)
                    and isinstance(screen.get("id"), str)):
                continue
            route = path.relative_to(directory).as_posix()
            for arguments in parameter_cases(screen, path):
                for preset, (width, height, shape) in sizes.items():
                    yield {
                        "interface": interface,
                        "route": route,
                        "source": path.relative_to(PROJECT).as_posix(),
                        "title": screen.get("title") or screen["id"],
                        "parameters": arguments,
                        "viewport": {"preset": preset, "width": width, "height": height, "shape": shape},
                    }


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--count", action="store_true", help="Print counts without listing cases")
    parser.add_argument("--interface", help="Limit the matrix to one authored interface")
    parser.add_argument("--route", help="Limit the matrix to one exact package-relative route")
    parser.add_argument("--preset", help="Limit the matrix to one display configuration")
    parser.add_argument("--limit", type=int, help="Return at most this many matching cases")
    args = parser.parse_args()
    if args.limit is not None and args.limit < 1:
        parser.error("--limit must be positive")
    if args.interface is not None and args.interface not in packages():
        parser.error(f"unknown interface: {args.interface}")
    if args.preset is not None and args.preset not in displays():
        parser.error(f"unknown display preset: {args.preset}")
    if args.route is not None:
        route = Path(args.route)
        if route.is_absolute() or ".." in route.parts or route.suffix != ".yaml":
            parser.error("--route must be a package-relative YAML path")

    matching = cases(args.interface, args.route, args.preset)
    selected = itertools.islice(matching, args.limit)
    if args.count:
        selected_displays = set()
        count = 0
        for case in selected:
            selected_displays.add(case["viewport"]["preset"])
            count += 1
        print(json.dumps({"type": "result", "displays": len(selected_displays), "cases": count, "review_requests": 3 * count}))
        return
    for case in selected:
        print(json.dumps({"type": "case", **case}, ensure_ascii=False, separators=(",", ":")))


if __name__ == "__main__":
    main()

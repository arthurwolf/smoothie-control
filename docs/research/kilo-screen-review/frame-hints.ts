import type { RenderFrame } from "@smoothie-control/contracts";
import type { ReviewControlScheme, ReviewHint } from "./request-context";

const prefix = "~hint.";

/** Report glyphs from the rendered decorations so the reviewer sees the same hint targets. */
export function frame_hints(frame: RenderFrame, scheme: ReviewControlScheme): ReviewHint[] {
    const owners = new Map(frame.nodes.map(node => [node.id, node]));
    const hints = [];
    for (const decoration of frame.nodes) {
        if (!decoration.decoration || !decoration.id.startsWith(prefix)) continue;
        const owner_id = decoration.id.slice(prefix.length);
        const owner = owners.get(owner_id);
        const triangle = decoration.draw?.find(primitive => primitive.kind === "triangle");
        const apex = triangle?.points[0];
        if (!owner || !apex || scheme === "none") {
            throw Error(`Unexpected key hint in rendered frame: ${decoration.id}`);
        }
        const x = apex.x - decoration.bounds.width / 2;
        const y = apex.y - decoration.bounds.height / 2;
        let glyph: string;
        switch (scheme) {
            case "cross":
                glyph = Math.abs(x) > Math.abs(y) ? (x > 0 ? "right" : "left") : (y > 0 ? "down" : "up");
                break;
            case "encoder":
                glyph = y > 0 ? "cw" : "ccw";
                break;
            case "two_button":
                glyph = "next";
                break;
        }
        hints.push({ owner_id, label: owner.text ?? owner.a11y.label ?? owner_id, glyph });
    }
    return hints;
}

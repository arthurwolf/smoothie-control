/** Controller metadata sent with each screenshot. */
export type ReviewControlScheme = "none" | "cross" | "encoder" | "two_button";

export interface ReviewHint {
    readonly owner_id: string;
    readonly label: string;
    readonly glyph: string;
}

export interface ScreenReviewContext {
    readonly case_id: string;
    readonly interface: string;
    readonly requested_route: string;
    readonly resolved_route: string;
    readonly title: string;
    readonly viewport: {
        readonly width: number;
        readonly height: number;
        readonly shape: "rect" | "round";
        readonly density: number;
        readonly orientation: string;
    };
    readonly parameters: Readonly<Record<string, string>>;
    readonly fixture: string;
    readonly theme: string;
    readonly control_scheme: ReviewControlScheme;
    readonly focused_node: string | null;
    readonly hints: readonly ReviewHint[];
}

const scheme_legend: Record<ReviewControlScheme, Readonly<Record<string, string>>> = {
    none: {},
    cross: { up: "Up", down: "Down", left: "Left", right: "Right" },
    encoder: { cw: "Rotate clockwise", ccw: "Rotate counterclockwise" },
    two_button: { next: "Next button" },
};

export interface ReviewRequestInput {
    readonly context: ScreenReviewContext;
    readonly source: string;
    readonly alias_source?: string;
    readonly component_docs: readonly { readonly name: string; readonly text: string }[];
    readonly available_doc_bytes: number;
}

/** Preserve complete screen source and include whole component definitions when the optional context budget permits. */
export function build_review_request(input: ReviewRequestInput): string {
    const sections = [
        JSON.stringify({ ...input.context, key_hint_legend: scheme_legend[input.context.control_scheme] }),
        "<resolved_screen_source>\n" + input.source + "\n</resolved_screen_source>",
    ];
    if (input.alias_source) {
        sections.push("<requested_alias_source>\n" + input.alias_source + "\n</requested_alias_source>");
    }
    let remaining = input.available_doc_bytes;
    for (const doc of input.component_docs) {
        const section = "<component_documentation>\n" + JSON.stringify(doc) + "\n</component_documentation>";
        const bytes = Buffer.byteLength(section);
        if (bytes > remaining) continue;
        sections.push(section);
        remaining -= bytes;
    }
    return sections.join("\n\n");
}

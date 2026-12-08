# Smoothie Control visual review experiment

The sample spans all 11 catalogued interface families. It includes a compact preparation flow, round and rectangular motion controls, two axis arguments, coarse and fine movement routes, file and maintenance lists, a tool detail, a heater, an override, setup and several dashboards. It is stratified for diversity and includes ordinary screens as well as constrained layouts. It cannot estimate the prevalence of defects in the full matrix.

The screenshots come from fresh headless Chromium runs of the previously built browser qualification harness. The harness uses a loopback simulator with fixed telemetry, feature flags and no physical controller connection. `screens.json` records the selected route, resolved route, display geometry, actual PNG dimensions and hash. The browser's Fit scale can change PNG dimensions relative to the engine viewport. The images show browser scene rendering, with physical panel paint and input behavior outside the experiment.

All reviewers use `rubric.txt` and the same PNGs. Reference agents review the batch independently. Gateway routes receive one image per request to fit single-image endpoints and allow retrying individual cells. The number of images in each model context differs between the two lanes. Treat observations as reviewer reports. Empty lists are explicit answers. Missing, rejected and malformed responses have their own recorded outcomes.

The gateway roster uses the latest scanner attempt and includes every route with at least one correct image answer. Automatic gateway routes can select different underlying providers. Each query uses the scanner adapter and its enabled Money paid proxies. The gateway runner records the returned model field when provided.

Reference routing used GPT-6 Luna, GPT-6.1 Terra and GPT-6.2 Sol at low effort. The review ran in two batches of 11 and nine images per reference agent. The gallery groups the resulting records by screenshot. These are independent comparison judgments, with usability suggestions and unverified visual observations left attributable to each reviewer.

The first-pass gateway records, including exact raw model replies, are kept in `first-pass/`. The normalized records in `results/` retain raw text. The normalization script only accepts complete findings with matching screen identifiers and restores a machine-readable wrapper or selects the required fields. Discarded wrappers and extra fields remain visible in the raw reply.

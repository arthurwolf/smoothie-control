# R20 operator observation harness lessons

- Use authored stable IDs and precheck every applicable source variant's action. A job home button can display 'Job · 25%' or 'Job paused' rather than 'Job'; dynamic caption filtering is only a disambiguator.
- An idle Job page with 'No job running' exposes Choose file, not recovery. Source-checked Settings → All tasks → Job workflow → Job recovery is the actual read-only route.
- Once the Job screen is running, the lower portion of its list is scrollable from the actual lower list region rather than the central control/telemetry area. In actual 800×480 and 600×450 CNC captures a wheel over that lower region exposed Detailed timing; center-wheel attempts did not.
- Timing typography varies by size: the panel-landscape renderer uses 0:02:05 and 0:04:10 while the smaller panels use 2m 05s and 4m 10s. The actual machine snapshot must match numbers, known/unknown validity and reported-name/path distinctions; display-format assertions should be variant-specific.
- 640×172 plotter running Job is visibly clipped on the right ('No rea...' and partially shown controls). Stable-ID selection and bounded center vertical + targeted horizontal wheel tests did not expose Detailed timing. Keep R20-S22 as actual blocked navigation, not a claim that every conceivable operator route is impossible. Parent was notified this supports existing A53 long-bar layout review. No new proposal without paired before/after renders.
- Long-bar active Alarm overlay warns cause unknown and 'Controller halted. Check before unlocking.' It prevents the planned normal recovery navigation. Do not unlock to qualify a read-only fixture; R20-S13 remains an intentional safety blocker, not evidence of a broken alarm protection mechanism.
- Exact query allowlist: cat /sd/config.ini -d, get status, M114, M105, $G, M27, progress. All mutation capabilities false and all host permission checkboxes unchecked. No real controller, motion, tool operation, laser emission, file job execution, unlock, pause or resume performed.

Review: ../../shift-notes.html#iris-r20-stories

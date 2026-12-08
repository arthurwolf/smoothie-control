# Prusa axis info

## Exact browser initial image match at 256×144

This initial frame matches the JPEG bytes of an [inspected frame](../laser/axis-info.md). SHA-256 `8b1c7f276fd413d1f9003c27722a620dccefada0db1d03348f54f31ba8c696f1`. Alternate states and interactions need separate evidence.

Historical round browser first frame at 360×360 with the synthetic profile (JPEG `32f1e9eb77733da11f82e323f4bab8e480d3425dbf7ddeea2a126d90f1092e01`). The historical header truncates to “Axis…”. X, Y and Z fit. The next axis is below the body clip and must be scrolled into view. Back and Stop are separately visible. No control was invoked. Current runtime, other geometries and interaction remain open.

### Historical desktop initial viewport

Browser replay JPEG SHA-256 `49710ccbad400c767802a436d93a08e53ab7907141c808bd50f6259b92fa0368` for prusa. X, Y, Z and A links, three unset machine coordinates and two unknown homing flags fit. Further observations continue below the scroll cue. No control was activated.

The [current axis observations review](../inventory/machine-health-workflow.md#axis-observations) records freshness, units, controller status and navigation checks.

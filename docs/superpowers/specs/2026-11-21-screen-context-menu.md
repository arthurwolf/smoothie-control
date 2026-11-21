# Smoothie Control screen context menu

The screen context menu is a quick route to Home, read-only machine status, and an optional shortcut chosen by the current screen's author. All three ways of opening it show the same rows in the same order, regardless of pointer location or focus. The existing item-level Contextual actions gesture remains available with its existing bindings and behavior.

## Opening and closing

- On touch, hold one finger on the active screen for 2,000 ms. Cancel if the finger moves more than 8 logical screen pixels from its starting point, starts scrolling, another contact joins, or the input is canceled. Successful recognition consumes the original press through release. Editable text and controls with an existing hold-to-repeat interaction keep their input behavior.
- With a mouse, right-click anywhere on the active panel surface, including its background. Suppress the native context menu only when the panel handles the event. Browser chrome, editor controls outside the panel, and native text editing keep their context menus.
- With physical controls, choose **Screen context menu** in the existing configurable button gestures and assign it to a supported button's double or triple press. Use existing timing and arbitration. Existing bindings and defaults remain valid.
- Open one instance per originating screen. Ignore repeat requests while loading or open and retire a pending request if its origin is replaced. Dismiss with Back, Escape where supported, or the visible Close control. Restore the origin's focus, scroll position, and pending edits. An already active modal owns its inputs.

## Menu rows

1. **Home** opens the current interface's Home through normal navigation. Apply the same pending-edit policy as normal navigation, including an existing confirmation where applicable.
2. **Machine status** opens a read-only view of the existing machine snapshot. Show the connection state, current job if known, and active alarms if known. Distinguish unavailable telemetry from confirmed idle or no alarms. Back from status returns directly to the originating screen with its state intact.
3. Optionally show one screen-authored shortcut with its own label, such as **File details** from Job Preview or **Show machine coordinates** where that read-only view exists. For the first release, this is a link to a read-only screen in the same interface. A missing, invalid, or unsafe shortcut leaves the two built-in rows usable. Favorited screens and changes to Home are outside the initial release.

The menu and status view must not issue machine commands. Machine-changing actions stay on their dedicated screens. Both views follow the active theme and shared geometry rules. Overflow scrolls continuously and physical focus brings the selected row into view.

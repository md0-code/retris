---
post_title: Miyoo Allium Input Mapping
author1: Retris maintainers
post_slug: miyoo-allium-input-mapping
microsoft_alias: n/a
featured_image: n/a
categories: [Documentation]
tags: [miyoo, allium, input]
ai_note: AI-assisted from device input-test logs.
summary: Raw Linux input mapping and intended Retris actions for Miyoo Allium.
post_date: 2026-05-13
---

## Miyoo Allium Input Mapping

This mapping was captured from `retris.log` during a temporary diagnostic run
started at `1970-05-30 09:19:28` on the device. Buttons were pressed in this
order:

```text
L, R, L2, R2, Menu, Select, Start, Left, Right, Up, Down, A, B, X, Y, Power
```

All captured events came from `/dev/input/event0`.

| Physical button | Linux code | Linux symbol | Retris button | In-game action | Menu action |
| --- | ---: | --- | --- | --- | --- |
| L | 18 | `KEY_E` | `L` | Unassigned | Unassigned |
| R | 20 | `KEY_T` | `R` | Unassigned | Unassigned |
| L2 | 15 | `KEY_TAB` | `L2` | Unassigned | Unassigned |
| R2 | 14 | `KEY_BACKSPACE` | `R2` | Unassigned | Unassigned |
| Menu | 1 | `KEY_ESC` | `Menu` | Pause/options trigger | Escape/back |
| Select | 97 | `KEY_RIGHTCTRL` | `Select` | Options | Options |
| Start | 28 | `KEY_ENTER` | `Start` | Confirm/menu enter | Confirm/menu enter |
| Left | 105 | `KEY_LEFT` | `Left` | Move left | Navigate/adjust left |
| Right | 106 | `KEY_RIGHT` | `Right` | Move right | Navigate/adjust right |
| Up | 103 | `KEY_UP` | `Up` | D-pad up | Navigate up |
| Down | 108 | `KEY_DOWN` | `Down` | D-pad down | Navigate down |
| A | 57 | `KEY_SPACE` | `A` | Rotate | Confirm/menu enter |
| B | 29 | `KEY_LEFTCTRL` | `B` | Hard drop | Escape/back |
| X | 42 | `KEY_LEFTSHIFT` | `X` | Hold/swap piece | Unassigned |
| Y | 56 | `KEY_LEFTALT` | `Y` | Soft drop | Unassigned |
| Power | 116 | `KEY_POWER` | `Power` | Unassigned | Unassigned |

## Notes

- `L2` and `R2` are intentionally unassigned. They previously overlapped with
  generic keyboard keys that were being interpreted as Select/back behavior.
- `Power` is intentionally unassigned in Retris so the firmware can handle it.
- `Menu` and `Select` are separate physical inputs on this device:
  `Menu` is `KEY_ESC`, while `Select` is `KEY_RIGHTCTRL`.
- If the device mapping changes after a firmware update, launch Retris with
  `--log`, press each button, and update this table from `retris.log`.
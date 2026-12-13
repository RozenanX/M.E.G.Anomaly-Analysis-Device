# Life in the Backrooms prototype

This branch adds a carried step-counter game to the existing `screen_game`
catalog without replacing the Dino, Tilt Orb, or Mole Smash games.

## Prototype flow

1. Open **Play** and select **BACKROOM**.
2. Complete the CH profile screen, then enter the safe room.
3. Choose **后室入口**, review the three carried supplies, and start the daily route.
4. Use **原型调试** in the safe room, or the browser inspector's
   **后室日常 · 计步与擦肩模拟** controls, to inject steps.
5. Every 500 route steps produces an event. Loot and trace events resolve
   automatically; spatial and entity events require a knob choice.
6. After four events and 2000 route steps, the device returns to the safe room.

The daily goal, current event, stats, inventory, research counters, death
count, and encounter cards are stored under the `Backroom` NVS namespace. The
browser adapter maps those values to `localStorage`.

## Controls

- Rotate: move the cursor, change a setting, or select an event response.
- Press: confirm or use the selected item.
- Press the knob twice quickly: return to the parent screen.
- Selecting a binary setting opens a separate `是 / 否` confirmation page.
- The safe room includes an explicit `退出后室日常` action, also guarded by the
  same confirmation page.
- In the simulator, the inspector buttons can start a route, inject 500 steps,
  and inject a consent-based encounter card.

## Social prototype

The communication page contains a full mail preview, a contact list, encounter
records, and the encounter privacy setting. The encounter card deliberately
contains only a display name and city. It is disabled by default. Production
Wi-Fi/ESP-NOW transport is not implemented in this browser prototype; the
debug action exercises the same local record and de-duplication path.

## Pixel assets and fonts

- Logical canvas: 106 × 56, rendered as exact 3× blocks inside 320 × 170.
- Body font: GuanZhi 8px, one-bit glyphs.
- Heading / emphasis fonts: BoutiqueBitmap9x9 regular and bold.
- No grayscale or alpha antialiasing is used by the game renderer.
- Regenerate the packed fonts from the bundled TTFs with:

```text
python scripts/bake_backroom_fonts.py
```

The supplied font files do not include a redistribution license. Confirm the
font licenses before publishing firmware or a public web build.

## Verification

- `scripts/tests/test_backroom_game.c`: route thresholds, event resolution,
  inventory, stats, death, encounter de-duplication and UI navigation.
- `scripts/tests/test_backroom_storage.c`: power-cycle save/restore using a
  local fake NVS.

The existing REPPO_OPEN non-commercial license and NXP GUI Guider notice still
apply.

## Browser builds on Windows

The repository can be served directly from a path containing Chinese
characters:

```text
python web-simulator/serve.py --port 8766
```

CMake's Windows command-line path handling cannot reliably compile sources
from such a path. If a rebuild is needed, map the firmware directory to an
ASCII drive and pass that location explicitly:

```text
subst X: H:\项目\后室日常\repo\REPPO_OPEN-main\REPPO_R2固件
$env:REPPO_SIM_HERE = "X:\web-simulator"
python X:\web-simulator\build.py --emsdk C:\path\to\emsdk
```

The checked-in `web-simulator/dist` directory is the already built result.

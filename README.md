# BMW CIC xDrive

**Switch xDrive off and on, watch the transfer case and clear DSC faults on the original BMW CIC HIGH screen**, driven with the
iDrive controller. No cable, no laptop, no adapter.

Runs as a native [CFW](https://github.com/pyr097/cic-plugin-framework) app on BMW E and F series cars with CIC HIGH.

![xDrive main page](docs/images/main.png)

> **Changing the state of a safety controller can have consequences for the vehicle.** The xDrive write and the automatic fault
> clear have not yet been confirmed on a car. You use this plugin at your own risk, and nothing here has been validated by BMW.

## What's new:

This is a **fork of [josemalm32/cic-xdrive](https://github.com/josemalm32/cic-xdrive)**, based on version 0.8.3.
The current build is **0.8.3 Release 2** (version 0.8.3.2). Compared with the original:

**Look**

- The full screen has the design of the [Live Monitor](https://github.com/pyr097/cic-live-monitor) and
  [CFW](https://github.com/pyr097/cic-plugin-framework) forks: the same colours, rows, buttons and value cards.
- Values are lined up on the right. Back, Refresh and the clear button are across the top.
- The clear button is red only when clearing is possible, and dimmed when it is not.
- **VTG details** shows three rows of cards at once, each with its unit in the corner.
- Long names use a second line or smaller letters instead of being cut off, also on 800 x 480 screens.
- **Disable at startup** reads on or off, like the settings of the other apps, instead of a tick box.

**Functions**

- On a car whose xDrive cannot be switched, the screen says **not on this car** instead of offering a button that does nothing.
- The menu entry opens the full screen directly, without pressing **Open xDrive** first.
- **German, French, Italian, Dutch, Portuguese, Polish and Russian** as well as English and Spanish.
- New **Language** row after VTG details. On Auto the app follows the CIC, and uses English when the CIC is in any other language.
- On the confirmation page the controller goes straight from **Cancel** to **Confirm clear**. It always starts on Cancel.

**Building**

- The full screen compiles again: a name in the source clashed with one of QNX 6.3.
- It builds on its own, without the CFW source next to it.
- Repeated builds are much faster, because the graphics library is compiled only once.

What the app sends to the car, and when, is the same as in the original (0.8.3). This fork has been tested on a PC only, not yet in a car.

## Which cars can do what

| Your car's controller | State shown | Switching off and on |
| --- | --- | --- |
| F series DSC `0F1620`, `0F1860`, `0F1BD0`, `0F2510`, `0F2850` | yes | yes |
| F10 / F11, DSC `0F1060` | yes | **no** |
| E series DXC `0BC1`, `0BC5`, `0BC8`, `0BC9`, `0BCA` with a transfer case | yes | yes |
| Any other | as far as the unit gives it | **no** |

Where switching is not possible, the row reads **Switching: not on this car** and **Disable at startup** reads **not available**.
The controller found is shown on the **VTG details** page. **No car has confirmed the disconnect yet.**

![Main page on a car that cannot be switched](docs/images/no-switch.png)

## Highlights

- **xDrive off and on** on [the cars that can](#which-cars-can-do-what), for the current ignition cycle, only at zero speed, and read back or confirmed by the controller.
- **Disable at startup** applies it again on every start.
- **Live torque** of the transfer case, requested and actual, also while driving.
- **Transfer case readings**: clutch, actuator, temperatures, loads and supply voltages, as far as the unit gives them.
- **DSC fault codes**, and clearing them after a confirmation.
- **BMW list as a way back**: if the full screen cannot run, the same rows appear as a BMW list.
- English, Spanish, German, French, Italian, Dutch, Portuguese, Polish and Russian, following the CIC language or set by hand.

## Main page

| xDrive on | xDrive off, a change waiting for the car to stop |
| --- | --- |
| ![Main page with xDrive on](docs/images/main.png) | ![Main page with xDrive off](docs/images/disabled.png) |

*All pictures are rendered on a PC from the code of the app, with sample values.*

| Row | What it does |
| --- | --- |
| **xDrive** | **Enabled** or **Disabled** as the controller reports it. On VGSG70 and VGSG90 it is the clutch state until the first change. |
| **Speed** | From the CIC. A dash replaces a missing or expired sample. |
| **Disable xDrive** / **Enable xDrive** | One button with the action that applies now. It is written at zero speed and verified. While a disable is active the app repeats it every minute until you press Enable. |
| **Disable at startup** | Every start disables xDrive, beginning right away when it is switched on. |
| **Faults** | Number of codes in the DSC. Opens the fault list and the clearing. |
| **VTG details** | Opens the transfer case page and requests a full reading. |
| **Language** | Auto, English, Español, Deutsch, Français, Italiano, Nederlands, Português, Polski, Русский. Each press goes to the next one. |

**Waiting for zero speed** appears below while a change is pending and the car is moving.

The controllers are read once at start. The app keeps scanning every 60 seconds only while xDrive is disabled, a disable was
pressed or **Disable at startup** is on. Only ignition on (KL15) is needed; the engine can stay off. A missing, expired or nonzero
speed sample, or an active speed lock, defers every write.

## Disabling xDrive

> **No car has confirmed the disconnect yet.** The requests are the ones of the BMW diagnosis files, but so far no owner has reported a car that drives with two wheels after them. Look at the row **xDrive** and at the CFW log, which keeps the request and the exact answer of the controller, and do not count on the disconnect for a dynamometer or for towing.

The change lasts for the current ignition cycle only. The controller drops it when the ignition goes off, so **Disable at startup** applies it again on each start.

| Series | Controller | Request | Confirmation |
| --- | --- | --- | --- |
| F | DSC `0F1620` · `0F1860` · `0F1BD0` · `0F2510` · `0F2850` | UDS `2E DB E1 00` off, `01` on (`LMV_FUNKTION`) | Read back `22 DB E1` |
| E | DXC `0BC1` · `0BC5` · `0BC8` · `0BC9` · `0BCA` with a transfer case | KWP `31 20 01` clutch passive, `31 20 00` active (`STEUERN_KUPPLUNG`) | Reply `71 20 xx` |

On the DSC `0F1060` (F10, F11) the plugin shows the state but does not change it.

After a verified change the plugin waits two seconds, reads the DSC fault list and clears it without asking again. Codes go to the CFW log and no file is saved. The screen shows no result line for the change itself. The CFW log keeps the answer to every write, also the rejected ones with their code. On E-series cars the plugin remembers the confirmed state for the session, because the controller has no read job for it.

## DSC fault codes

| Fault list | Clearing |
| --- | --- |
| ![DSC fault codes with their status](docs/images/faults.png) | ![Confirmation before clearing](docs/images/confirm.png) |
| **While the car is moving** | **After clearing** |
| ![Clearing not possible while moving](docs/images/faults-moving.png) | ![Clear verified, no faults left](docs/images/faults-cleared.png) |

**Clear DSC faults removes the entire fault memory of the DSC.** The clear that follows an xDrive change is automatic. This page offers the same operation by hand, with a confirmation step. Park the vehicle and keep the ignition on.

1. Open **Faults** and review the codes. Use **Next page** for lists longer than 12 entries.
2. Select **Clear DSC faults** and review the scope. Choose **Cancel** to return or **Confirm clear** to proceed.
3. The worker checks the controller identity and the fault list again, saves a timestamped report in the plugin data directory (the automatic clear skips the report) and checks for a recent zero speed sample before submitting the request.
4. The page shows the result of the follow-up read. If verification is unavailable, choose **Refresh** to read the DSC again.

## VTG details

| VGSG90 | VGSG90, end of the list |
| --- | --- |
| ![Readings of a VGSG90 transfer case](docs/images/vtg.png) | ![Supply voltage and faults](docs/images/vtg-end.png) |
| **LMV_84 (E84)** | **LMV_01** |
| ![Readings of an LMV_84 transfer case](docs/images/vtg-e84.png) | ![Readings of an LMV_01 transfer case](docs/images/vtg-lmv01.png) |

Turn the controller to move through the cards.

Select **Refresh** to request a new reading or **Back** to return. Each scheduled scan also updates the page while it is open.

| Reading | VGSG70 and VGSG90 | LMV_84 (E84) | LMV_01 |
| --- | --- | --- | --- |
| Controller identification | VTG and DSC | VTG and DSC | VTG and DSC |
| Torque | Requested and actual, Nm | Requested and actual, Nm | Requested and actual, Nm, with signal qualifiers |
| Clutch | Operating state, fault and thermal load | Operating state and fault | Clutch stage, protection and emergency mode |
| Actuator | Current, position, temperature and thermal load | — | Actuator stage and position status |
| Power supply | KL30 and KL30g | — | KL30 and KL30B |
| Other readings | Oil temperature, VTG speed and engine rpm | — | Controller state |
| Fault memory | Total and up to six codes with status | Total and up to six codes with status | Total and up to six codes with status |

While this page is open the torque is read again every few seconds, also while driving. The CFW log keeps each reading, and one before and one after every xDrive change.

A dash means no usable measurement was returned. The overview and VTG fault counts refer to separate control units.

## Languages

| Italian | German |
| --- | --- |
| ![Main page in Italian](docs/images/language-italian.png) | ![Transfer case readings in German](docs/images/language-german.png) |
| **French** | **Spanish** |
| ![Fault list in French](docs/images/language-french.png) | ![Main page in Spanish](docs/images/language-spanish.png) |
| **Russian** | **Polish** |
| ![Main page in Russian](docs/images/language-russian.png) | ![Fault list in Polish](docs/images/language-polish.png) |
| **Portuguese** | **Dutch** |
| ![Transfer case readings in Portuguese](docs/images/language-portuguese.png) | ![Main page in Dutch](docs/images/language-dutch.png) |

With **Language** on **Auto** the app follows the CIC, and uses English when the CIC is in a language it does not have. The choice is
remembered, also after updating the app. It is separate from the language of CFW and of the other apps.

On the full screen, Spanish, German, French and Italian are written without accents. Dutch, Portuguese, Polish and Russian have all
their letters.

The BMW list, and the row that opens the app, are drawn by the CIC with its own font, which may not have every letter. In Polish
they are written without the Polish accents. In Russian they are in Russian when the CIC itself is in Russian, and in English on any
other CIC.

## Screen sizes

| 800 x 480, main page | 800 x 480, VTG details |
| --- | --- |
| ![Main page on an 800 x 480 CIC](docs/images/main-800.png) | ![Transfer case readings on an 800 x 480 CIC](docs/images/vtg-800.png) |

## Installation

Needs [CFW](https://github.com/pyr097/cic-plugin-framework) 0.12.0 or later and `REMOTE_HMI` active.

1. Install CFW first, if the car does not have it yet: follow the steps of
   [CFW](https://github.com/pyr097/cic-plugin-framework).
2. [Build](#building) the ZIP of this app, extract it to the root of a FAT32 USB stick and insert it with the CIC running.
3. Open **Settings > CFW** and install or update **xDrive**. It replaces the original xDrive, because both use the same app id.
   **Disable at startup** keeps its setting.
4. Restart the CIC, then open **Vehicle information > xDrive**. The first read starts on its own.

**Coming from 0.9.1 or 0.9.2 of this fork:** this version has a lower number, because it now follows the number of the
original. The CFW installer stick never replaces an app with a lower number by itself, so update it in **Settings > CFW**.

```text
USB/
└── plugins/
    └── cic-xdrive/
        ├── plugin.ini
        ├── xdrive.so
        ├── renderer
        ├── LICENSE.md
        └── NOTICE.md
```

The settings are in the data folder of the app: `request.cfg` for the startup request and `language.cfg` for the language.

## iDrive controls

| Action | Control |
| --- | --- |
| Move through the rows, buttons and cards | Turn, or move up or down |
| Press a button, open a page, change a setting | Press |
| Go back a page, cancel a clearing, or leave | Back |

**Vehicle information > xDrive** opens the full screen by itself within about a second. After leaving with Back, the page shows one
row, **Open xDrive**: press it to return, or go Back once more to the BMW menu. The same row stays if the CIC sends no car data, for
example with the ignition off.

## How it works

The module `xdrive.so` runs inside the BMW interface and holds all the logic. It talks to the car from a background thread, through
the diagnosis service of the CIC. The program `renderer` runs in a process of its own and only draws the rows it receives.

The worker identifies the DSC and transfer case before choosing a decoder. The controller identifier determines which reading appears on screen.

| Protocol | Controller identifiers | Reading |
| --- | --- | --- |
| KWP | VGSG90 `0950` · VGSG70 `0D60` | Clutch state and fault from `STATUS_KUPPLUNG` |
| UDS | DSC `0F1620` · `0F1860` · `0F1BD0` · `0F2510` · `0F2850` | LMV function activation flag |

For example, the VGSG response byte `0x02` produces **Ready** and **No fault** on the detail page. The low nibble describes readiness and the high nibble describes the clutch fault. The DSC fault count comes from a separate request.

Use **CFW log export** to collect the request and response data, DSC fault codes and the first three samples of each HMI signal. The module subscribes to speed, parking brake and speed lock. The [CFW subscription guide](https://github.com/pyr097/cic-plugin-framework/blob/main/docs/develop/hmi-data.md) describes how background delivery works.

## Building

Requirements: Windows with Python 3.10+ and QNX Momentics 6.3 for SH4 (`QNX_HOST`/`QNX_TARGET`, default `C:/QNX630`). The CFW
source is not needed. The first build downloads LVGL and compiles it; later builds reuse it.

```powershell
python build.py
```

It writes `out/xDrive-<version>.zip`. With the USB ZIP of CFW as argument it also writes one package with both:

```powershell
python build.py CFW-0.12.4-usb.zip
```

The tests need a PC GCC with pthreads, such as MinGW:

```powershell
python tests/run.py
```

| Source | Responsibility |
| --- | --- |
| [src/module.c](src/module.c) | HMI events, background worker, 60 second scan and settings |
| [src/screen.h](src/screen.h) | The rows of every page, in all languages |
| [src/lang.h](src/lang.h) | Choice of the language |
| [src/fullscreen.h](src/fullscreen.h), [src/look.h](src/look.h) | Full screen: controller, messages to the renderer, titles and row styles |
| [src/renderer.c](src/renderer.c) | Draws the full screen |
| [src/letters.c](src/letters.c) | Letters that the LVGL fonts lack |
| [src/vtg.h](src/vtg.h) | Transfer case measurement decoding and unit conversions |
| [src/service.h](src/service.h) | xDrive on/off writes, automatic and manual DSC fault clearing |
| [src/scan.h](src/scan.h) | Controller identification, clutch decoding and fault retrieval |
| [plugin.ini](plugin.ini) | CFW menu registration and module startup |
| [tests/run.py](tests/run.py) | Desktop tests: diagnosis, settings, controller and every screen in every language |

## License

The original software is available under the [PolyForm Noncommercial License 1.0.0](LICENSE.md).
You may use, modify and share it for noncommercial purposes under those terms.
For commercial use, including sales, paid installations and bundling with a paid product
or service, contact [josemalm32](https://github.com/josemalm32) for a separate license.

See [NOTICE.md](NOTICE.md) for the required attribution and third-party terms. This fork is distributed under the same license.

## Credits

- Original project: [cic-xdrive](https://github.com/josemalm32/cic-xdrive) by
  [josemalm32](https://github.com/josemalm32).
- It uses parts of [BMW Diagnostics](https://github.com/josemalm32/cic-bmw-diagnostics), also by josemalm32.
- The app runs on [CFW](https://github.com/pyr097/cic-plugin-framework), also by josemalm32.
- Graphics use [LVGL](https://lvgl.io) and its Montserrat font.

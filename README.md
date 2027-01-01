# BMW CIC xDrive

> **This version** is made and maintained by [pyr097](https://github.com/pyr097), with Claude. It is based on the
> [original](https://github.com/josemalm32/cic-xdrive) by josemalm32.

**Switch xDrive off and on, watch the transfer case and clear DSC faults on the original BMW CIC HIGH screen**, driven with the
iDrive controller. No cable, no laptop, no adapter.

Runs as a native [CFW](https://github.com/pyr097/cic-plugin-framework) app on BMW E and F series cars with CIC HIGH.

![xDrive main page](docs/images/main.png)

> [!TIP]
> **Recommended way to install:** [BMW CIC USB Suite](https://github.com/pyr097/bmw-cic-usb-suite), a Windows app that makes the USB stick for you. [How](#recommended-bmw-cic-usb-suite)

**More for your CIC:** live engine data and fault codes, Android Auto and CarPlay, [see below](#more-for-your-cic).

> **Changing the state of a safety controller can have consequences for the vehicle.** [Two cars](#disabling-xdrive), both with the DSC
> `0F1060`, have confirmed the xDrive change so far; no car with another controller has. **While xDrive is off, the warning lights of ABS, DSC and the brakes can come on. Treat ABS
> and stability control as not working then**, and switch **xDrive** on again. You use this plugin at your own risk, and nothing here has been validated by BMW.

## What's new:

This is a **fork of [josemalm32/cic-xdrive](https://github.com/josemalm32/cic-xdrive)**, based on version 0.8.7.
The current build is **0.8.7 Release 3** (version 0.8.7.3). Compared with the original:

**Look**

- One main page: the settings on the left, and on the right **the car from above with the wheels that are driven in green**.
- The full screen has the design of the [Live Monitor](https://github.com/pyr097/cic-live-monitor) and
  [CFW](https://github.com/pyr097/cic-plugin-framework) forks: the same colours, rows, buttons and value cards.
- Values are lined up on the right. Back, Refresh and the clear button are across the top.
- The clear button is red only when clearing is possible, and dimmed when it is not.
- **Transfer case** shows three rows of cards at once, each with its unit in the corner.
- Long names use a second line or smaller letters instead of being cut off, also on 800 x 480 screens.
- **xDrive** and **Disable at startup** are switches, like the settings of the other apps.

**Functions**

- On a car whose xDrive cannot be switched, the screen says **not on this car** instead of offering a button that does nothing.
- The menu entry opens the full screen directly, without pressing **Open xDrive** first.
- **German, French, Italian, Dutch, Portuguese, Polish and Russian** as well as English and Spanish, also for the new texts of 0.8.4.
- New **Language** row after Transfer case. On Auto the app follows the CIC, and uses English when the CIC is in any other language.
- On the confirmation pages the controller goes straight from **Cancel** to the confirm button. It always starts on Cancel.

**New in 0.8.7 Release 3**

- **Clearing the DSC faults on the E series** uses `14 FF FF` now, the request in BMW's own files for these control units. Some refused the earlier
  `14 FF 00` or did nothing. As in BMW Diagnostics 0.5.2 by josemalm32. The F series was right already.

**New in 0.8.7 Release 2** ([issue 1](https://github.com/pyr097/cic-xdrive/issues/1))

- **A change no longer waits for the app's own readings.** The torque shown on the main page left the shared connection of CFW open for 15 seconds, and
  the change was refused meanwhile. Now CFW gives the car free at once. This needs the [latest CFW](https://github.com/pyr097/cic-plugin-framework/releases/latest)
  (0.12.7 Release 4); with an older one the app waits longer than before.
- **Cancel always cancels.** A change cancelled while the connection was still opening could be sent a moment later. Now the app asks again right before
  the command.
- **More readings of the transfer case LMV_84** (X1 E84, X5 E70 40d): current and position of the actuator, and both supply voltages.
- The CFW log names the version of the app at every press of the switch.
- First reports of cars that confirm the change: [disabling xDrive](#disabling-xdrive).

**New in 0.8.7 Release 1** (from the original 0.8.6 and 0.8.7)

- **X5 E70 whose transfer case has no test bench mode** (LMV_84 with DSC `0BC5`): the clutch is opened through the DSC, after a question and only at
  zero speed. The warning lights of ABS, DSC and the brakes come on. [Read this first](#lmv_84-x1-e84-and-x5-e70-40d).
- **Fewer changes and readings that fail without a reason.** A message of the CIC about an earlier reply (MOST error `04/0C`) no longer ends a request
  of the connection of the app's own.
- The original's fix that lets the commands reach the car was already here, since 0.8.5 Release 2.

**New in 0.8.5 Release 5**

- **Works better next to other apps that read the car.** Only one of them may get the diagnosis service of the CIC at a time. Readings now go through
  the connection that CFW shares among its apps, as in Live Monitor. A change waits for its turn and keeps its connection until it is done
  ([issue 1](https://github.com/pyr097/cic-xdrive/issues/1)).
- **Diagnosis busy** tells when another app is using the service, instead of **No answer from the car**. The last state of xDrive stays on
  the screen for up to 3 minutes.
- The CFW log keeps every press of the switch and the step at which a connection failed.
- An app that never lets go of the service can still block a change. Close it and try again.

**New in 0.8.5 Release 4**

- **New main page.** The car shows what drives it: green wheels and shafts are driven, dark ones are not, and yellow ones are about to change.
  Beside it are the torque of the front axle and the speed.
- **xDrive is one switch** instead of a row for the state and another one for the change.
- **The app opens by itself from the menu in every case**, as CFW and Live Monitor do. In a parked car that sent no data, the row
  **Open xDrive** stayed before.
- A second push right after the page opens does not turn the switch by mistake.
- **Waiting for zero speed** shows only while a change is really pending.
- While the main page is open, the app also reads the torque of the transfer case every few seconds, as its own page does. The commands
  that switch xDrive are the same as before.

**New in 0.8.5 Release 3**

- **5 Series E60 and E61 with xDrive** (DSC `0BC2`) can be switched. BMW's own file for this DSC has the same command as for the other E series
  cars. It has not been tried in a car.
- The switching commands, their answers and the readings of the transfer case were compared with BMW's own diagnosis files on a PC. They are the same.

**New in 0.8.5 Release 2**

- **Switching xDrive now reaches the car.** In every version before, also the original, a filter inside the app stopped its own command, and
  the screen said **No answer from the car**. Found and fixed by [Jpo805](https://github.com/Jpo805). Only the exact commands
  of the [table below](#disabling-xdrive) are let through.
- **Check Disable at startup after updating.** If it was on, it had no effect until now. From this version on it really switches xDrive
  off at every start.

**From the original 0.8.4 and 0.8.5**

- **Speed is right again.** It was read as ten times the real one, and above 40 km/h it was a dash. Zero was always right.
- The button follows the real state of the car, and a pending change can be cancelled.
- If the car does not take a change, the screen says why, with the code of the controller.
- F01, F10 and F11 (DSC `0F1060`) can be switched, and so can other F series cars whose DSC has the function.
- X1 E84 and X5 E70 40d (transfer case LMV_84) are switched through the transfer case. [Read this first](#lmv_84-x1-e84-and-x5-e70-40d).
- Pressing the button while the app is reading the car is no longer forgotten.

**Building**

- The full screen compiles again: a name in the source clashed with one of QNX 6.3.
- It builds on its own, without the CFW source next to it.
- Repeated builds are much faster, because the graphics library is compiled only once.

The commands to the car are the same as in the original (0.8.7). The app is tested on a PC and in a car. Compatibility with other cars and CIC versions comes from the
original project.
Before you switch xDrive off, read [disabling xDrive](#disabling-xdrive).

## Which cars can do what

| Your car's controller | State shown | Switching off and on |
| --- | --- | --- |
| F series DSC `0F1060` (F01, F10, F11), `0F1620`, `0F1860`, `0F1BD0`, `0F2510`, `0F2850` | yes | yes |
| Any other F series DSC that answers the state, in a car with a transfer case | yes | yes |
| E series DXC `0BC1`, `0BC2` (E60, E61), `0BC5`, `0BC8`, `0BC9`, `0BCA` with transfer case VGSG70 or VGSG90 | yes | yes |
| E series with transfer case LMV_84 (X1 E84, X5 E70 40d) | yes | [test bench mode](#lmv_84-x1-e84-and-x5-e70-40d) only, or the DSC on an E70 without it; asked every time, not at startup |
| Any other | as far as the unit gives it | **no** |

Where switching is not possible, the row reads **Switching: not on this car** and **Disable at startup** reads **not available**.
The controller found is shown on the **Transfer case** page. [Two cars](#disabling-xdrive) with the DSC `0F1060` have confirmed the change so far.

![Main page on a car that cannot be switched](docs/images/no-switch.png)

## Highlights

- **xDrive off and on** on [the cars that can](#which-cars-can-do-what), for the current ignition cycle, only at zero speed, and read back or confirmed by the controller. The LMV_84 is [different](#lmv_84-x1-e84-and-x5-e70-40d).
- **Disable at startup** applies it again on every start.
- **Live torque** of the transfer case, requested and actual, also while driving.
- **Transfer case readings**: clutch, actuator, temperatures, loads and supply voltages, as far as the unit gives them.
- **DSC fault codes**, and clearing them after a confirmation.
- **BMW list as a way back**: if the full screen cannot run, the same rows appear as a BMW list.
- English, Spanish, German, French, Italian, Dutch, Portuguese, Polish and Russian, following the CIC language or set by hand.

## Main page

| All four wheels driven | Rear wheels only |
| --- | --- |
| ![Main page with xDrive on](docs/images/main.png) | ![Main page with xDrive off](docs/images/disabled.png) |

*All pictures are rendered on a PC from the code of the app, with sample values.*

| Row | What it does |
| --- | --- |
| **xDrive** | A switch: on is all-wheel drive, off is rear-wheel drive. The change is written at zero speed and verified. While one is pending, press again to cancel it. A rejected change is not repeated, and one without an answer is tried three times. Once xDrive is off, the app switches it off again if the car turns it back on. With the LMV_84 it is the [test bench mode](#lmv_84-x1-e84-and-x5-e70-40d) or, on some E70, the DSC, after a question. |
| **Disable at startup** | Every start disables xDrive, beginning right away when it is switched on. Not available with the LMV_84. |
| **DSC faults** | Number of codes in the DSC. Opens the fault list and the clearing. |
| **Transfer case** | Opens the transfer case page and requests a full reading. |
| **Language** | Auto, English, Español, Deutsch, Français, Italiano, Nederlands, Português, Polski, Русский. Each press goes to the next one. |

The right side shows the car from above:

- **AWD** or **RWD**, as the controller reports it. On VGSG70 and VGSG90 it is the clutch state until the first change.
- **Green** is driven, **dark** is not, and **yellow** is a change that waits. All dark means that the state is not known.
- **Front axle**: the torque that the transfer case sends to the front. **Speed** comes from the CIC. A dash replaces a missing value.
- The line at the top says **Waiting for zero speed** while a change is pending and the car is moving. If the car does not take a change, it says
  **Rejected by the car** with the code of the controller, **Change not confirmed** or **No answer from the car**. **Diagnosis busy** means that another app is using the diagnosis service.

| A change waiting for the car to stop | After a rejected change |
| --- | --- |
| ![Main page while a change is pending](docs/images/waiting.png) | ![Main page after a rejected change](docs/images/rejected.png) |

The controllers are read once at start. The app keeps scanning every 60 seconds only while xDrive is disabled, a change is
pending or **Disable at startup** is on. Only ignition on (KL15) is needed; the engine can stay off. A missing, expired or nonzero
speed sample, or an active speed lock, defers every write.

## Disabling xDrive

> **Two cars have confirmed the change so far**, both with DSC `0F1060` and transfer case `0F1480`: a 530d xDrive F11 and a 740d xDrive F01. The DSC took the
> command and read back off, and later on again. The owner of the F11 also noticed that the front wheels were no longer driven. Nobody has measured it yet, and no car
> with another controller has confirmed it. Look at the car on the main page and at the CFW log, which keeps the request and the exact answer of the controller, and do not count on the disconnect for a dynamometer or for towing.

> While xDrive is off, the DSC of these two cars stored the fault `480684`. BMW describes it as "emergency controller active or LMV inactive", so it is
> expected. The app clears it after the change.

> **Before 0.8.5 Release 2 the command never left the CIC.** Expect it to have an effect now. An owner of an E70 whose DSC took the clutch
> command `31 20 01` reports that the DSC stored the fault `5DE8`, and that the **ABS, DSC, parking brake and brake lights stayed on** until xDrive
> was enabled again. Try it for the first time standing still, away from traffic.

With the DSC functions (all but the LMV_84) the change lasts for the current ignition cycle only. The controller drops it when the ignition goes off, so **Disable at startup** applies it again on each start.

| Series | Controller | Request | Confirmation |
| --- | --- | --- | --- |
| F | DSC `0F1060` · `0F1620` · `0F1860` · `0F1BD0` · `0F2510` · `0F2850`, and any other that answers `22 DB E1` in a car with a transfer case | UDS `2E DB E1 00` off, `01` on (`LMV_FUNKTION`) | Read back `22 DB E1` |
| E with VGSG70 or VGSG90 | DXC `0BC1` · `0BC2` · `0BC5` · `0BC8` · `0BC9` · `0BCA` | KWP `31 20 01` clutch passive, `31 20 00` active (`STEUERN_KUPPLUNG`) | Reply `71 20 xx` |
| E with LMV_84 (`1230`: E84, E70 40d) | Transfer case `0x19` | `2E F0 16 01 FF 01 4E 10` clutch open, `2E F0 16 00 FF 00 4E 20` normal (`STEUERN_PRUEFSTAND`) | Read back `22 40 12` |
| E70 with LMV_84 that answers `7F 22 31` to `22 40 12`, DXC `0BC5` | DSC `0x29` | KWP `31 20 01` clutch passive, `31 20 00` active, after a confirmation | Reply `71 20 xx` |

If the car has none of these functions, the screen says **Switching: not on this car**.

After a verified change through the DSC the plugin waits two seconds, reads the DSC fault list and clears it without asking again. Codes go to the CFW log and no file is saved. The screen shows no result line for a change that worked. The CFW log keeps the answer to every write, also the rejected ones with their code. On cars with a VGSG the plugin remembers the confirmed state for the session, because the controller has no read job for it.

### LMV_84: X1 E84 and X5 E70 40d

On these cars the transfer case controls its own clutch, and most ignore the request to the DSC. The app uses the **test bench mode** of
the transfer case instead, a workshop function that keeps the clutch open. The normal control of the front axle stops while it is on.
**It has not been tested on a car.**

![Question before the test bench mode](docs/images/lmv84-confirm.png)

- Use it in a closed area only, never on public roads.
- It asks for a confirmation every time, only at zero speed, and never runs at startup.
- If the state cannot be read back, the app sends the normal mode again.
- Switch **xDrive** on before you leave the area. Whether the mode ends with the ignition is not documented.
- The DSC faults are not cleared after the change.

**E70 without the test bench mode.** Some LMV_84 refuse that mode (`7F 22 31`). On an E70 with DSC `0BC5` the app then uses the clutch command of the
DSC, with the same rules: a closed area, a question every time, zero speed, never at startup. One owner reported that his DSC takes the command.
This app has only been tried with it on a PC.

- **While xDrive is off, the ABS, DSC, parking brake and brake warning lights are on** and the DSC stores the fault `5DE8`. Treat ABS and stability
  control as not working.
- If the DSC does not confirm the change, the app sends the normal state again, up to three times.
- The app remembers the state, because it cannot be read. After an ignition change it can be out of date.

![Question before the DSC opens the clutch](docs/images/e70-confirm.png)


## DSC fault codes

| Fault list | Clearing |
| --- | --- |
| ![DSC fault codes with their status](docs/images/faults.png) | ![Confirmation before clearing](docs/images/confirm.png) |
| **While the car is moving** | **After clearing** |
| ![Clearing not possible while moving](docs/images/faults-moving.png) | ![Clear verified, no faults left](docs/images/faults-cleared.png) |

**Clear DSC faults removes the entire fault memory of the DSC.** The clear that follows an xDrive change is automatic. This page offers the same operation by hand, with a confirmation step. Park the vehicle and keep the ignition on.

1. Open **DSC faults** and review the codes. Use **Next page** for lists longer than 12 entries.
2. Select **Clear DSC faults** and review the scope. Choose **Cancel** to return or **Confirm clear** to proceed.
3. The worker checks the controller identity and the fault list again, saves a timestamped report in the plugin data directory (the automatic clear skips the report) and checks for a recent zero speed sample before submitting the request.
4. The page shows the result of the follow-up read. If verification is unavailable, choose **Refresh** to read the DSC again.

## Transfer case

| VGSG90 | VGSG90, end of the list |
| --- | --- |
| ![Readings of a VGSG90 transfer case](docs/images/vtg.png) | ![Supply voltage and faults](docs/images/vtg-end.png) |
| **LMV_84 (E84)** | **LMV_01** |
| ![Readings of an LMV_84 transfer case](docs/images/vtg-e84.png) | ![Readings of an LMV_01 transfer case](docs/images/vtg-lmv01.png) |

Turn the controller to move through the cards.

Select **Refresh** to request a new reading or **Back** to return. Each scheduled scan also updates the page while it is open.

| Reading | VGSG70 and VGSG90 | LMV_84 (E84, E70 40d) | LMV_01 |
| --- | --- | --- | --- |
| Controller identification | VTG and DSC | VTG and DSC | VTG and DSC |
| Torque | Requested and actual, Nm | Requested and actual, Nm | Requested and actual, Nm, with signal qualifiers |
| Clutch | Operating state, fault and thermal load | Operating state and fault | Clutch stage, protection and emergency mode |
| Actuator | Current, position, temperature and thermal load | Current and position | Actuator stage and position status |
| Power supply | KL30 and KL30g | KL30 and KL30g | KL30 and KL30B |
| Other readings | Oil temperature, VTG speed and engine rpm | — | Controller state |
| Fault memory | Total and up to six codes with status | Total and up to six codes with status | Total and up to six codes with status |

While this page or the main page is open, the torque is read again every few seconds, also while driving. The CFW log keeps each reading, and one before and one after every xDrive change.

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

| 800 x 480, main page | 800 x 480, transfer case |
| --- | --- |
| ![Main page on an 800 x 480 CIC](docs/images/main-800.png) | ![Transfer case readings on an 800 x 480 CIC](docs/images/vtg-800.png) |

## More for your CIC

| Live Monitor | CFW, the app manager |
| --- | --- |
| [![Live Monitor: power and torque gauges](https://raw.githubusercontent.com/pyr097/cic-live-monitor/main/docs/images/drive-gauges.png)](https://github.com/pyr097/cic-live-monitor) | [![CFW: the app manager with the installed apps](https://raw.githubusercontent.com/pyr097/cic-plugin-framework/main/docs/images/manager-installed.png)](https://github.com/pyr097/cic-plugin-framework) |

- **[Live Monitor](https://github.com/pyr097/cic-live-monitor)**: live engine data, particulate filter and fault codes, full screen.
- **[CFW](https://github.com/pyr097/cic-plugin-framework)**: the app manager that xDrive and Live Monitor run on. It installs, updates and removes the apps on the CIC.
- **[Android Auto](https://github.com/pyr097/bmw-cic-androidauto)** and **[CarPlay](https://github.com/pyr097/bmw-cic-mmi)**, by cable or wireless. Each needs a stick of its own, apart from CFW.

**[USB Suite](https://github.com/pyr097/bmw-cic-usb-suite)**, a Windows app, makes the stick for any of these projects, always with the latest versions.

## Installation

> [!IMPORTANT]
> xDrive 0.8.7 Release 3 requires the latest version of CFW: **[latest CFW](https://github.com/pyr097/cic-plugin-framework/releases/latest)**. `REMOTE_HMI` must be active.

### Recommended: BMW CIC USB Suite

[BMW CIC USB Suite](https://github.com/pyr097/bmw-cic-usb-suite) is a free app for Windows 10 and 11 that makes the stick for you, always with the latest
version. Nothing to extract, and nothing to install on the PC.

[![USB Suite: CFW with Live Monitor and xDrive](https://raw.githubusercontent.com/pyr097/bmw-cic-usb-suite/main/docs/images/install.png)](https://github.com/pyr097/bmw-cic-usb-suite)

1. **[Download BMW-CIC-USB-Suite.exe](https://github.com/pyr097/bmw-cic-usb-suite/releases/latest/download/BMW-CIC-USB-Suite.exe)** and open it. If Windows says it protected your PC, press
   **More info > Run anyway**: the app is not signed.
2. Choose **CFW + Plugins** and leave **xDrive** on. CFW is always included. **Live Monitor** is up to you.
3. Insert a USB stick, tick the red box and press **Erase and make stick**. **Everything on the stick is erased.**
4. With the CIC fully started, insert the stick and leave it in until the CIC restarts by itself. Then open **Vehicle information > xDrive**.

To remove only xDrive, use **Settings > CFW** in the car. The **Uninstall** tab of the app removes CFW with all its apps.

### By hand, with the ZIP

1. Install the **[latest CFW](https://github.com/pyr097/cic-plugin-framework/releases/latest)** first, also if the car has an older one: follow
   [its steps](https://github.com/pyr097/cic-plugin-framework#readme).
2. Extract the ZIP of the [latest release](https://github.com/pyr097/cic-xdrive/releases/latest) to the root of a FAT32 USB stick and insert it
   with the CIC running. You can also [build it yourself](#building).
3. Open **Settings > CFW** and install or update **xDrive**. It replaces the original xDrive, because both use the same app id.
   **Disable at startup** keeps its setting.
4. Restart the CIC, then open **Vehicle information > xDrive**. The first read starts on its own.

### Good to know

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
row, **Open xDrive**: press it to return, or go Back once more to the BMW menu. The BMW list,
used when the full screen cannot run, has the same functions as rows, with **Disable xDrive**, **Enable xDrive** and **Cancel change** as one button.

## How it works

The module `xdrive.so` runs inside the BMW interface and holds all the logic. It talks to the car from a background thread, through
the diagnosis service of the CIC. The program `renderer` runs in a process of its own and only draws the rows it receives.

The worker identifies the DSC and transfer case before choosing a decoder. The controller identifier determines which reading appears on screen.

| Protocol | Controller identifiers | Reading |
| --- | --- | --- |
| KWP | VGSG90 `0950` · VGSG70 `0D60` | Clutch state and fault from `STATUS_KUPPLUNG` |
| UDS | DSC `0F1060` · `0F1620` · `0F1860` · `0F1BD0` · `0F2510` · `0F2850` | LMV function activation flag |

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
python build.py CFW-0.12.7-usb.zip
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
| [src/turn.h](src/turn.h) | Opens the full screen by itself from the menu |
| [src/renderer.c](src/renderer.c) | Draws the full screen |
| [src/car_art.h](src/car_art.h), [tools/car_art.py](tools/car_art.py) | The pictures of the car, and the program that draws them |
| [src/letters.c](src/letters.c) | Letters that the LVGL fonts lack |
| [src/vtg.h](src/vtg.h) | Transfer case measurement decoding and unit conversions |
| [src/service.h](src/service.h) | xDrive on/off writes, automatic and manual DSC fault clearing |
| [src/link.c](src/link.c) | Connection to the car: shared through CFW for readings, an own one for changes |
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
- [Jpo805](https://github.com/Jpo805) found why the switch never reached the car, and fixed it.
- The app runs on [CFW](https://github.com/pyr097/cic-plugin-framework), also by josemalm32.
- Graphics use [LVGL](https://lvgl.io) and its Montserrat font.

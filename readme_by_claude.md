# nRF52840 Matter Door Lock

A Seeed **XIAO nRF52840** running a **Matter-over-Thread** door lock, commissioned
directly into **Apple Home** via a HomePod mini (Thread border router). Flashed
over **USB-C** using the board's UF2 bootloader — **no SWD debugger needed**.

On "Unlock", it pulses **D0 high for 500 ms** to trigger a house door, then
auto-relocks itself.

---

## What it does
| Event | D0 (door trigger) | LED | Apple Home |
|---|---|---|---|
| Boot / locked | LOW | off | Locked |
| Home → Unlock | **HIGH** (~50 ms after the tap) | green on | Unlocked |
| +500 ms later (automatic) | back to LOW | green off | Locks itself again |

---

## Hardware
- Seeed **XIAO nRF52840** (non-Sense), powered by USB-C or battery
- **HomePod mini** (or Apple TV 4K) as the Thread border router — required
- A **data-capable** USB-C cable (charge-only cables won't enumerate)
- Optional: a momentary button on **D10 → GND** (pairing / factory reset)

---

## 1. Install the toolchain (one-time)
1. Install **Visual Studio Code**.
2. In VS Code → **Extensions** (Ctrl+Shift+X) → search **"nRF Connect for VS Code"**
   and install the **Extension Pack**.
3. Click the **nRF Connect** icon in the left activity bar to open its **Welcome**
   view. Work down the checklist:
   - **Install prerequisites** → accept the prompts.
   - **Install nRF Connect SDK** → choose **v3.3.1**. This downloads several GB
     (SDK + toolchain) into `C:\ncs\v3.3.1` — let it finish.
4. *(Optional)* Install **nRF Connect for Desktop** if you want its standalone
   Serial Terminal; the VS Code **nRF Terminal** (below) is enough.

> **Path rule:** keep this project on a **local path with no spaces** (e.g.
> `C:\Users\<you>\Desktop\nRF52840_Matter_Door_Lock`). Spaces ("Google Drive")
> and cloud-synced folders break Zephyr builds.

## 2. Open this project
- nRF Connect sidebar → **Applications** panel → **Add an existing application** →
  select this folder.
- *(Starting from scratch instead?* Use **Create a new application → Copy a sample
  → "Matter - Door Lock"** (`samples/matter/lock`), then apply the files in this
  repo: `prj.conf`, `sysbuild.conf`, `boards/xiao_ble_nrf52840.overlay`, `src/`.)

## 3. Add a build configuration
- In the app, click **Add build configuration** and set:
  - **Board target:** `xiao_ble/nrf52840`  *(plain XIAO; use `…/sense` for the Sense)*
  - **Extra CMake arguments:** *(leave empty)*
  - **System build (sysbuild):** enabled
- Click **Build Configuration / Build**.

> **Pristine builds:** after adding a *new* file (e.g. a new overlay) delete the
> `build/` folder so it's re-detected. Editing existing `prj.conf` / `sysbuild.conf`
> / source does **not** need this — a normal Build re-reads them.

## 4. Flash over USB-C (no debugger)
1. Build the firmware. Output: `build/nRF52840_Matter_Door_Lock/zephyr/zephyr.uf2`.
2. Run **`deploy.bat`**, then **double-tap** the XIAO reset button. It waits for the
   bootloader drive, copies the `.uf2`, and the board reboots into the app.

> Do **not** use the extension's "Flash" button — it expects an SWD probe and will
> error. The UF2 path above is how we flash.

## 5. Commission into Apple Home
- Manual pairing code: **`3494-560-6850`** (`34945606850`); setup passcode `11223344`.
- iPhone → Home → **Add Accessory → More options → Enter Code…** → type the code →
  accept the **"Uncertified Accessory"** notice.
- It advertises as **"Door Device"**. The commissioning window opens automatically
  on boot, and also on a **D10** button press.

---

## Wiring / pinout
| Pin | Function |
|-----|----------|
| **D0** (P0.02) | Lock actuator out — pulses **HIGH ~500 ms** on unlock (share GND with the door board) |
| **D10** (P1.15) | Optional button to GND: tap = open pairing window (15 min), hold ~3 s = factory reset |

## LEDs
| LED | Meaning |
|-----|---------|
| **Blue** | Status only: slow blink = no network · fast blink = advertising/pairing · very fast = commissioning · **off = connected** (energy saving) |
| **Green** | On while the door is open (same ~500 ms window as D0) |
| **Red** | Flashes 1 s on / 1 s off when the battery drops below 10 % (`src/battery.cpp`) |

## Serial console (UART/CDC shell)
USB-C CDC at **115200 baud**. Open it in VS Code: Ctrl+Shift+P → **"nRF Terminal:
Start terminal and connect to port"** → pick the XIAO's COM port. The Matter shell
is enabled (`CONFIG_CHIP_LIB_SHELL=y`); press **Tab** to auto-complete and **`help`**
for the full list.

| Command | What it does |
|---|---|
| `help` | List all available shell commands |
| `matter` | List the Matter sub-commands |
| `matter onboardingcodes ble` | Print the QR payload (`MT:…`), the `qrcode.html` URL, and the manual pairing code |
| `matter config` | Show VendorId, ProductId, HardwareVersion, **PinCode**, **Discriminator** |
| `matter device factoryreset` | Wipe the fabric + Thread credentials, reboot **unprovisioned** (back to pairing) |
| `matter device opencommissioningwindow` | Open the commissioning window (pairing mode) |
| `matter device closecommissioningwindow` | Close the commissioning window |
| `matter ble adv start` | Start BLE advertising |
| `matter ble adv stop` | Stop BLE advertising |
| `kernel reboot cold` | Reboot the device |

> USB is **only switched on while a cable is connected** (see *Power consumption*).
> Plugging in at any time brings the COM port up within a second; anything logged
> while no cable was connected is discarded. To see the boot output, boot **with**
> the cable already plugged in.

Printed automatically on boot:
- `=== Door Device firmware booted: blue=status, green=door, D0=actuator ===`
- the onboarding `SetupQRCode` + `qrcode.html` URL + manual code (from `AppTask::Init`)
- `Battery: <mV> (<%>)` at ~5 s, then every minute (from `src/battery.cpp`)

> `factoryreset` is the no-button way to re-pair; the alternative is holding a wired
> **D10** button ~6 s.

---

## Changing the passcode (SPAKE2+)
The device stores a **SPAKE2+ verifier** that is cryptographically derived from the
passcode. If you change the passcode but not the verifier, **commissioning fails**.
Use the included generator to keep them in sync.

1. **Pick a valid 8-digit passcode.** Any value `1`–`99999998` *except* the
   spec-banned trivial ones: `00000000`, `11111111`, `22222222` … `99999999`,
   `12345678`, `87654321`.
2. **Generate the verifier + manual code** (needs Python with the `cryptography`
   package — the SDK toolchain Python already has it):
   ```
   C:\ncs\toolchains\<id>\opt\bin\python.exe gen_spake2p.py 13572468
   ```
   (replace `13572468` with your passcode). It self-tests against the known
   defaults, then prints the **manual code** and the **verifier**.
3. **Update `prj.conf`** with the two printed values:
   ```
   CONFIG_CHIP_DEVICE_SPAKE2_PASSCODE=13572468
   CONFIG_CHIP_DEVICE_SPAKE2_TEST_VERIFIER="<paste verifier here>"
   ```
4. **Rebuild + reflash** (section 3–4). To re-pair with the new code, **factory
   reset** first (hold D10 ~3 s, or `matter device factoryreset` in the shell),
   then add it in Home with the new manual code.

> Note: the *passcode* can be memorable, but the 11-digit *manual code* Apple Home
> asks for is derived from it (passcode + discriminator + check digit) — it can't be
> chosen freely. You type it once; Home remembers it. Discriminator default: `0xF00`
> (3840); pass it as the 2nd arg to the script to change it.

---

## Key config (the non-obvious bits that make it work)
`sysbuild.conf`:
- `SB_CONFIG_BOOTLOADER_NONE=y` — single image for the UF2 bootloader (no MCUboot)
- `SB_CONFIG_MATTER_OTA=n`, `SB_CONFIG_MATTER_FACTORY_DATA_GENERATE=n`

`prj.conf`:
- `CONFIG_CHIP_BOOTLOADER_NONE=y` — stop Matter pulling in the MCUboot DFU image-manager
- `CONFIG_CHIP_FACTORY_DATA_NONE=y` + `CONFIG_CHIP_OTA_REQUESTOR=n` — no factory-data partition; built-in test certs
- `CONFIG_CHIP_NFC_ONBOARDING_PAYLOAD=n` — XIAO has no NFCT driver (link error otherwise)
- `CONFIG_CHIP_MALLOC_SYS_HEAP_SIZE=40960`, `CONFIG_MBEDTLS_HEAP_SIZE=16384` —
  the 10 KB default starves SPAKE2+ and **breaks commissioning**
- `CONFIG_CHIP_ENABLE_PAIRING_AUTOSTART=y` — opens the commissioning window on boot
  (no physical button required)

`boards/xiao_ble_nrf52840.overlay` adds a phantom `buttons` node (the lock sample
won't compile without one) and the `lock_actuator` output on D0.

---

## Power consumption
Runs as a Matter **ICD / Thread Sleepy End Device** (MTD-SED, SIT mode). Measured on
battery with a multimeter in series with the battery (no USB cable):

| Firmware state | Sleep baseline | Notes |
|---|---|---|
| Before power fixes | **~1.4–1.6 mA** | spikes to ~5 mA; HFXO pinned on permanently |
| UARTE0 disabled only | ~1.4 mA | barely changed: UARTE0 wasn't the culprit |
| + VBUS-gated USB | **~6–12 µA** | blips to ~1.2 mA on each radio poll (meter under-reads short peaks) |

**What fixed it:** the nRF USB driver requests the 16 MHz HFXO the moment USB is
*enabled* (cable or not) and only releases it on disable — and the XIAO board default
enables USB at boot. Now:
- `CONFIG_CDC_ACM_SERIAL_ENABLE_AT_BOOT=n` (`prj.conf`) — USB is initialized but not enabled
- `src/usb_vbus_gate.c` — enables USB on cable plug-in (VBUS ready), disables it on
  unplug (VBUS removed), plus a one-off VBUS check at boot. Shell/logs still work
  whenever a cable is connected.
- `&uart0 { status = "disabled"; }` (overlay) — the physical UART pins are unused
  (console is USB-CDC); kept off as good practice.

**Poll interval:** `CONFIG_CHIP_ICD_SLOW_POLL_INTERVAL=1000` (Nordic default 2500) —
the device asks the HomePod for queued messages every 1 s, so an "unlock" from Apple
Home arrives within ~1 s. Outgoing reports (e.g. doorbell) are sent immediately and
don't wait for a poll. Shorter = faster response but proportionally more radio wake-ups.

**Measuring tips:** measure on the **battery** side. Any USB cable carrying 5 V
(even with data lines cut) counts as "plugged in" and switches USB — and the HFXO — on.

## Gotchas we hit
- The `XIAO-BOOT` drive's 3 files (INFO_UF2.TXT etc.) are normal — seeing that drive
  means you're in **bootloader mode** (double-tap). Single-tap / replug to run firmware.
- The USB-CDC console swallows the boot log (the port re-enumerates on reset) — use
  the shell commands instead of trying to catch boot output.
- `matter ble adv start` only advertises; it does **not** open the commissioning
  window. `CONFIG_CHIP_ENABLE_PAIRING_AUTOSTART=y` does.

## TODO: battery level reporting (parked)
Goal: show battery % + low-battery warning in Apple Home. Two parts:

**1. Matter data model — add the Power Source cluster (0x002F).**
- The lock's data model (`src/default_zap/`) has no Power Source cluster; the only
  NCS sample that does is **`smoke_co_alarm`** (`server cluster PowerSource` on its
  endpoint) — use it as the donor.
- The build uses the **committed** `zap-generated/` files (`chip_configure_data_model`
  with `BYPASS_IDL`), so editing `lock.matter` alone does nothing — you must
  **regenerate** `zap-generated/` from an edited `lock.zap`.
- That needs the **ZAP tool**, which isn't installed. Bootstrap it with
  `modules/lib/matter/scripts/tools/zap/zap_download.py`, edit `lock.zap` (add the
  Power Source cluster to endpoint 1, e.g. via `west zap-gui`), then regenerate with
  `scripts/tools/zap/generate.py`. Keep the zap version matched to the SDK.

**2. Firmware — read the LiPo. ✅ DONE** (`src/battery.cpp` + the overlay's `&adc`
channel). Reads AIN7/P0.31 via the onboard divider (enable P0.14), logs
`Battery: <mV> (<%>)` every minute, and flashes the **red LED** below 10 %.
- **Calibrate:** compare the logged mV to a multimeter and adjust `kDividerNum`/
  `kDividerDen` (and the empty/full thresholds) in `src/battery.cpp`.
- Only **part 1** remains: feed `Battery::Percent()` into the Power Source cluster's
  `BatPercentRemaining` + `BatChargeLevel` so the % shows in Apple Home.

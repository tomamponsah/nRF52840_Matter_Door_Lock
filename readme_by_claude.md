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
| Red | Unused |

## Serial console
USB-C CDC at **115200 baud**. To open it: Ctrl+Shift+P → **"nRF Terminal: Start
terminal and connect to port"** → pick the XIAO's COM port. Useful shell commands:
- `matter onboardingcodes ble` — print the QR + manual pairing code
- `matter config` — show passcode / discriminator
- `matter ble adv start` — start BLE advertising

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

## Gotchas we hit
- The `XIAO-BOOT` drive's 3 files (INFO_UF2.TXT etc.) are normal — seeing that drive
  means you're in **bootloader mode** (double-tap). Single-tap / replug to run firmware.
- The USB-CDC console swallows the boot log (the port re-enumerates on reset) — use
  the shell commands instead of trying to catch boot output.
- `matter ble adv start` only advertises; it does **not** open the commissioning
  window. `CONFIG_CHIP_ENABLE_PAIRING_AUTOSTART=y` does.

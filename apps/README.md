# Writing an app

An app is a folder here, `apps/<name>/`, and an ESP-IDF component of its own: its sources, its assets, the tools
that make them (`tools/`), and its home screen icon. It talks to the badge only through the OS headers,
`#include "badge/badge.h"` (`components/os/include/badge/`, one header per service, each documented at the top).
How the OS works underneath: [docs/os.md](../docs/os.md).

## The folder
```
apps/hello/
  CMakeLists.txt
  hello.c
```
`CMakeLists.txt` lists the sources and everything the app includes beyond the OS:
```cmake
idf_component_register(SRCS "hello.c" PRIV_REQUIRES os)
```
Common extras: `stb` (stb_image: JPEG, PNG, zlib), `esp_http_client` + `mbedtls` (HTTPS with
`esp_crt_bundle_attach`), `esp_timer`, `esp_wifi` (ESP-NOW), `esp_netif`, `cricket`. `EMBED_FILES` puts an asset in
flash (see `video/`). A managed dependency goes in the app's own `idf_component.yml` (see `settings/`, `update/`).

`hello.c` ends with the app's descriptor, named `app_<name>`:
```c
#include <string.h>
#include "badge/badge.h"

static void run(void)
{
    ui_keys(NULL, NULL, NULL, "Home"); // what each button does, shown beside it in the top bar
    memset(fb, 0, sizeof fb);
    text(48, TOP + 48, 4, "Hello", true);
    ui_frame(1);
    ui_close(); // the screen sits still
    while (btn_get(-1) != BTN_B) {}
}

static void icon(int x, int y) // ICON x ICON px at (x, y): white on the black base
{
    icon_base(x, y);
    box(x + 48, y + 48, 80, 80, false);
}

const app_t app_hello = {"Hello", icon, run};
```
Optional `app_info_t` metadata supplies `.info` (purpose), `.credit` (verified source) and `.launch_info = true`
when every button is occupied; register its pointer in `main/apps.c` alongside the unchanged app descriptor. A free button labeled Info may call `ui_info()`; preserve the app's timer/drawer
behavior across the modal card. Use `ui_info_until(&saved)` when a background save must dismiss it.

Then add it to `main/apps.c`: one `extern` and one line in `apps[]`, where it should sit on the home screen.

## The rules
- **`run()` takes over the badge** on the home screen's task (16 KB stack). Returning goes back home; most apps
  never return. Holding MENU + and MENU - together for 0.4 s restarts the badge into the home screen from any app,
  so a game must not need that chord. The press that opened the app has been flushed, and the panel starts all white
  with no session open.
- **Draw below `TOP`.** Rows 0..`TOP`-1 (48 px) are the OS top bar: button labels, the app's name, username, OS
  version, battery. `ui_frame` draws it over `fb`.
- **Label the buttons** with `ui_keys(plus, minus, a, b)`: each label shows beside its button (MENU + above A on the
  left, MENU - above B on the right). Every app starts with none.
- **Frames.** Draw into `fb` (960x672, 1 bit, 1 = black) with `box`, `outline`, `text`, then `ui_frame(1)`. A frame
  is a calm whole-screen update, ~3.5-4 frames/s at best (~1.6 on the rare E2969JS084 panel): only the pixels that
  changed move, nothing flashes. `ui_frame` returns while the panel pulls, so draw the next frame meanwhile; run game logic on its own
  clock (a second task that calls `ui_frame` with the latest state, as `snake/` does), not one step per frame. An
  unchanged frame costs nothing. Ink is dark red, erased ink leaves a light ghost: `ui_wipe()` (~2.8 s) at scene
  changes. `ui_close()` when the screen will sit still.
- **Tasks** that call `ui_frame`, `ui_close` or `ui_wipe` need a stack of 6 KB or more: the frame is sent from the
  caller's task.
- **Wi-Fi and ranging.** Radar and Messages independently default to app-only activity; each Options menu can save
  Always on. `wifi_connect()` joins the saved network and `wifi_on()` gives a bare radio for ESP-NOW: both suspend
  shared activity. Done with the network but staying in the app: `wifi_off()`, then `ranging_start()`. This resumes
  the saved/foreground policy, not unconditional ranging. Home clears app-only scopes and resumes that policy.
  Never use ESP-NOW while the OS radio service runs.
- **USB.** On the home screen the badge must always be flashable, with its log on the USB console: an app that makes
  USB a host, or installs the USB serial driver to read the port itself, gets the badge restarted when it returns.
- **Settings** are `cfg_get` / `cfg_set` strings; the keys in use are listed in `badge/settings.h`. A new key needs a
  field in the Settings app to be edited.
- **Sound** (`snd_*`) and the **LEDs** are stopped and turned off when the app returns home; the LEDs also at boot.
- Keep it small and in the style of the code around it. Never commit `.bin` files or personal data.

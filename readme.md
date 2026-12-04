# Steam Bridge GDExtension

A Godot 4 C++ GDExtension port of [godot-steam-api](https://github.com/samsface/godot-steam-api). It keeps the Godot 3 plugin's native Steam API classes while replacing GDNative/NativeScript with GDExtension and Godot 4 types.

## Setup

```bash
git submodule update --init --recursive
# Download the Steamworks SDK separately, then extract it to lib/steam-sdk.
./dev.sh
```

On Windows, run `bash dev.sh` from Git Bash. To keep the SDK elsewhere, use `STEAM_SDK_PATH=/path/to/sdk bash dev.sh`. The default binding target is Godot **4.7**; override it with `GODOTCPP_API_VERSION=4.6 bash dev.sh` when using a supported older Godot version.

The SDK must contain `public/steam/steam_api.h` and its normal `redistributable_bin` folder. `dev.sh` installs the platform runtime beside the GDExtension. When moving the addon to a game project, copy the **entire** `addons/steam_bridge` directory—not only `steam_bridge.dll`. On Windows, `steam_api64.dll` must sit alongside `steam_bridge.dll`; without it Windows reports loader error 126. Keep the SDK and redistributables subject to Valve's Steamworks SDK distribution terms.

The native Godot 4 classes preserve the Godot 3 plugin's shape:

```gdscript
var api := SteamAPI.new()
if api.init():
	var stats := SteamUserStats.new()
	stats.set_achievement("gator_god")
	stats.store_stats()

func _process(_delta: float) -> void:
	api.run_callbacks()
```

Use your real Steam App ID and call `run_callbacks()` every frame. For local exported builds, provide `steam_appid.txt` next to the executable; do not ship it.

Enable the **Steam Bridge** plugin in Godot to add the `Steam` autoload automatically. It preserves the Godot 3 facade: `Steam.user`, `Steam.user_stats`, `Steam.friends`, `Steam.utils`, and `Steam.apps` remain safe proxies when Steam is unavailable. Disable integration for a storefront/export through the `steam_bridge/disable_integration` Project Setting or the `disable_steam_integration` export feature; calls become no-ops and asynchronous leaderboard calls still emit `done`.

Debug builds report a missing platform Steam runtime, missing `steam_appid.txt` for local exports, failed `SteamAPI_Init`, and the Godot-editor-launched-through-Steam conflict.

## Native API

`SteamAPI`, `SteamUser`, `SteamUserStats`, `SteamFriends`, `SteamUtils`, and `SteamApps` are ported. Achievement/stat, leaderboard, rich-presence, overlay, Steam Deck, language, and subscription APIs retain their Godot 3 method names. Leaderboard calls return `SteamCallback`, whose `done` signal carries the result object.

## CI

The workflow follows the supplied template's build/package model. Since Valve's SDK cannot be redistributed by this repository, configure a private SDK source or artifact before enabling release builds in CI.

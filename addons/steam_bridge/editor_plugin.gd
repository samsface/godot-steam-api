@tool
extends EditorPlugin

const DISABLE_SETTING := "steam_bridge/disable_integration"
const AUTOLOAD_PATH := "res://addons/steam_bridge/steam.gd"

func _enter_tree() -> void:
	if not ProjectSettings.has_setting(DISABLE_SETTING):
		ProjectSettings.set_setting(DISABLE_SETTING, false)
		ProjectSettings.set_initial_value(DISABLE_SETTING, false)
	if not ProjectSettings.has_setting("autoload/Steam"):
		add_autoload_singleton("Steam", AUTOLOAD_PATH)

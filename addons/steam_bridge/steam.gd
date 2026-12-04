## Godot 4 compatibility facade for the Godot 3 godot-steam-api workflow.
## Add as an autoload named `Steam`. Calls are safe when Steam is disabled.
extends Node

const DISABLE_SETTING := "steam_bridge/disable_integration"
const GODOT_STEAM_APP_ID := 404790

signal leaderboard_scores
enum LeaderboardUploadScoreMethod { None = 0, KeepBest = 1, ForceUpdate = 2 }
enum LeaderboardDataRequest { Global = 0, GlobalAroundUser = 1, Friends = 2, Users = 3 }
enum OverlayToStoreFlag { None = 0, AddToCart = 1, AddToCartAndShow = 2 }
enum LeaderboardSortMethod { None = 0, Ascending = 1, Descending = 2 }
enum LeaderboardDisplayType { None = 0, Numeric = 1, TimeSeconds = 2, TimeMilliSeconds = 3 }

class Callback extends RefCounted:
	signal done(result)
	func complete(result = null) -> void: done.emit(result)

class Proxy:
	var _object: Object
	var _owner: Node
	func _init(object: Object, owner: Node) -> void:
		_object = object
		_owner = owner
	func call_(method: StringName, args: Array = [], fallback = null):
		return _object.callv(method, args) if _object else fallback
	func callback_(method: StringName, args: Array = []) -> Object:
		if _object:
			var callback = _object.callv(method, args)
			if callback: return callback
		var result := Callback.new()
		_owner._keep_callback_alive(result)
		result.call_deferred("complete", null)
		return result

class SteamUserProxy extends Proxy:
	func get_steam_id(): return call_(&"get_steam_id")

class SteamUserStatsProxy extends Proxy:
	func set_stat(name: String, value, store := true) -> bool:
		var success := false
		if value is float: success = set_statf(name, value) or set_stati(name, int(value))
		elif value is int: success = set_stati(name, value) or set_statf(name, float(value))
		if success and store: store_stats()
		return success
	func get_stat(name: String):
		var result: Array = get_statf(name)
		if result.size() > 1 and result[0]: return result[1]
		result = get_stati(name)
		return result[1] if result.size() > 1 and result[0] else null
	func set_statf(name: String, value: float) -> bool: return call_(&"set_statf", [name, value], false)
	func get_statf(name: String) -> Array: return call_(&"get_statf", [name], [false])
	func set_stati(name: String, value: int) -> bool: return call_(&"set_stati", [name, value], false)
	func get_stati(name: String) -> Array: return call_(&"get_stati", [name], [false])
	func set_achievement(name: String) -> bool: return call_(&"set_achievement", [name], false)
	func clear_achievement(name: String) -> bool: return call_(&"clear_achievement", [name], false)
	func get_achievement(name: String) -> bool: return call_(&"get_achievement", [name], false)
	func get_num_achievements() -> int: return call_(&"get_num_achievements", [], 0)
	func get_achievement_name(index: int) -> String: return call_(&"get_achievement_name", [index], "")
	func indicate_achievement_progress(name: String, current: int, maximum: int) -> bool: return call_(&"indicate_achievement_progress", [name, current, maximum], false)
	func request_current_stats() -> bool: return call_(&"request_current_stats", [], false)
	func reset_all_stats(achievements_too: bool) -> bool: return call_(&"reset_all_stats", [achievements_too], false)
	func store_stats() -> bool: return call_(&"store_stats", [], false)
	func find_leaderboard(name: String) -> Object: return callback_(&"find_leaderboard", [name])
	func find_or_create_leaderboard(name: String, sort_method: int, display_type: int) -> Object: return callback_(&"find_or_create_leaderboard", [name, sort_method, display_type])
	func upload_leaderboard_score(leaderboard, method: int, score: int, details: PackedInt32Array) -> Object: return callback_(&"upload_leaderboard_score", [leaderboard, method, score, details])
	func download_leaderboard_entries(leaderboard, request: int, begin: int, end: int) -> Object: return callback_(&"download_leaderboard_entries", [leaderboard, request, begin, end])
	func get_downloaded_leaderboard_entry(entries, index: int, max_details: int): return call_(&"get_downloaded_leaderboard_entry", [entries, index, max_details])
	func get_leaderboard_entry_count(leaderboard) -> int: return call_(&"get_leaderboard_entry_count", [leaderboard], 0)

class SteamFriendsProxy extends Proxy:
	signal game_overlay_activated(active)
	func _init(object: Object, owner: Node) -> void:
		super(object, owner)
		if _object: _object.game_overlay_activated.connect(func(active): game_overlay_activated.emit(active))
	func request_user_information(user, require_name_only: bool) -> bool: return call_(&"request_user_information", [user, require_name_only], false)
	func get_friend_persona_name(user) -> String: return call_(&"get_friend_persona_name", [user], "")
	func get_persona_name() -> String: return call_(&"get_persona_name", [], "")
	func activate_game_overlay(dialog: String) -> void: call_(&"activate_game_overlay", [dialog])
	func activate_game_overlay_to_web_page(url: String) -> void: call_(&"activate_game_overlay_to_web_page", [url])
	func activate_game_overlay_to_store(app_id: int, where: int) -> void: call_(&"activate_game_overlay_to_store", [app_id, where])
	func set_rich_presence(key: String, value: String) -> bool: return call_(&"set_rich_presence", [key, value], false)
	func clear_rich_presence() -> void: call_(&"clear_rich_presence")

class SteamUtilsProxy extends Proxy:
	func get_app_id() -> int: return call_(&"get_app_id", [], 0)
	func is_running_on_steam_deck() -> bool: return call_(&"is_running_on_steam_deck", [], false)

class SteamAppsProxy extends Proxy:
	func get_current_game_language() -> String: return call_(&"get_current_game_language", [], "")
	func get_available_game_languages() -> String: return call_(&"get_available_game_languages", [], "")
	func is_subscribed_app(app_id: int) -> bool: return call_(&"is_subscribed_app", [app_id], false)

var api: SteamAPI
var user: SteamUserProxy
var user_stats: SteamUserStatsProxy
var friends: SteamFriendsProxy
var utils: SteamUtilsProxy
var apps: SteamAppsProxy
var _pending_callbacks: Array[Callback] = []

func _ready() -> void:
	process_mode = Node.PROCESS_MODE_ALWAYS
	_make_safe_proxies()
	if _steam_disabled():
		print("Steam integration disabled")
		return
	if _debug_runtime_checks_failed(): return
	api = SteamAPI.new()
	if not api.init():
		api = null
		_report_error("SteamAPI_Init failed. Start Steam, verify the App ID, and make sure the Steam runtime is deployed. Exported debug builds require steam_appid.txt beside the executable unless launched by Steam.")
		return
	user = SteamUserProxy.new(SteamUser.new(), self)
	user_stats = SteamUserStatsProxy.new(SteamUserStats.new(), self)
	user_stats.request_current_stats()
	friends = SteamFriendsProxy.new(SteamFriends.new(), self)
	utils = SteamUtilsProxy.new(SteamUtils.new(), self)
	apps = SteamAppsProxy.new(SteamApps.new(), self)
	if utils.get_app_id() == GODOT_STEAM_APP_ID:
		_report_error("Godot was launched through Steam. Launch the editor outside Steam; Steam only supports one active application at a time.")

func _process(_delta: float) -> void:
	if api: api.run_callbacks()
func _exit_tree() -> void:
	if api: api.shutdown()
func _steam_disabled() -> bool:
	return OS.has_feature("disable_steam_integration") or bool(ProjectSettings.get_setting(DISABLE_SETTING, false))
func _make_safe_proxies() -> void:
	user = SteamUserProxy.new(null, self)
	user_stats = SteamUserStatsProxy.new(null, self)
	friends = SteamFriendsProxy.new(null, self)
	utils = SteamUtilsProxy.new(null, self)
	apps = SteamAppsProxy.new(null, self)
func _debug_runtime_checks_failed() -> bool:
	if not OS.is_debug_build(): return false
	var runtime_by_platform := {"Windows": "steam_api64.dll", "Linux": "libsteam_api.so", "macOS": "libsteam_api.dylib"}
	var runtime := str(runtime_by_platform.get(OS.get_name(), ""))
	if not runtime.is_empty() and not FileAccess.file_exists("res://addons/steam_bridge/" + runtime):
		_report_error("Missing %s. Run dev.sh or copy the matching Steamworks redistributable into res://addons/steam_bridge/." % runtime)
		return true
	if not OS.has_feature("editor") and not FileAccess.file_exists(OS.get_executable_path().get_base_dir().path_join("steam_appid.txt")):
		_report_error("Missing steam_appid.txt beside the debug executable. Add your Steam App ID as its only contents, or launch through Steam.")
		return true
	return false
func _report_error(message: String) -> void: push_error("Steam: " + message)
func _keep_callback_alive(callback: Callback) -> void:
	_pending_callbacks.append(callback)
	callback.done.connect(func(_result): _pending_callbacks.erase(callback), CONNECT_ONE_SHOT)
func is_init() -> bool: return api != null and api.is_init()
func set_achievement(name: String) -> void:
	if user_stats.set_achievement(name): user_stats.store_stats()
func get_achievement(name: String) -> bool: return user_stats.get_achievement(name)
func clear_achievement(name: String) -> void:
	if user_stats.clear_achievement(name): user_stats.store_stats()

func set_leaderboard_score(leaderboard_name: String, score: int, method := LeaderboardUploadScoreMethod.KeepBest, details := PackedInt32Array(), sort_method := -1, display_type := LeaderboardDisplayType.Numeric) -> Callback:
	var callback := Callback.new(); _keep_callback_alive(callback)
	_set_leaderboard_score_async(leaderboard_name, score, method, details, sort_method, display_type, callback)
	return callback
func _set_leaderboard_score_async(name: String, score: int, method: int, details: PackedInt32Array, sort_method: int, display_type: int, callback: Callback) -> void:
	var request = user_stats.find_or_create_leaderboard(name, sort_method, display_type) if sort_method > 0 else user_stats.find_leaderboard(name)
	var found = await request.done
	if found and found.get_leaderboard_found(): await user_stats.upload_leaderboard_score(found.get_leaderboard(), method, score, details).done
	callback.complete(null)
func get_leaderboard_entry_count(leaderboard_name: String) -> Callback:
	var callback := Callback.new(); _keep_callback_alive(callback); _get_leaderboard_entry_count_async(leaderboard_name, callback); return callback
func _get_leaderboard_entry_count_async(name: String, callback: Callback) -> void:
	var found = await user_stats.find_leaderboard(name).done
	callback.complete(user_stats.get_leaderboard_entry_count(found.get_leaderboard()) if found and found.get_leaderboard_found() else 0)
func get_leaderboard_scores(leaderboard_name: String, begin: int, end: int, request := LeaderboardDataRequest.Global, max_details := 0) -> Callback:
	var callback := Callback.new(); _keep_callback_alive(callback); _get_leaderboard_scores_async(leaderboard_name, begin, end, request, max_details, callback); return callback
func _get_leaderboard_scores_async(name: String, begin: int, end: int, request: int, max_details: int, callback: Callback) -> void:
	var scores: Array = []
	var found = await user_stats.find_leaderboard(name).done
	if found and found.get_leaderboard_found():
		var download = await user_stats.download_leaderboard_entries(found.get_leaderboard(), request, begin, end).done
		if download:
			for index in download.get_entry_count():
				var entry = user_stats.get_downloaded_leaderboard_entry(download.get_entries(), index, max_details)
				if entry:
					var steam_id = entry.get_steam_id_user()
					scores.append({"global_rank": entry.get_global_rank(), "score": entry.get_score(), "details": entry.get_details(), "id": steam_id.get_account_id() if steam_id else 0, "is_player": steam_id and user.get_steam_id() and steam_id.get_account_id() == user.get_steam_id().get_account_id(), "persona_name": friends.get_friend_persona_name(steam_id) if steam_id else ""})
	callback.complete(scores)
func activate_game_overlay_to_web_page(url: String) -> void: friends.activate_game_overlay_to_web_page(url)
func activate_game_overlay_to_store(app_id: int, where := OverlayToStoreFlag.None) -> void: friends.activate_game_overlay_to_store(app_id, where)

#include "register_types.h"
#include "steam_api_gd.h"

#include <gdextension_interface.h>
#include <godot_cpp/godot.hpp>

using namespace godot;

void initialize_steam_bridge_module(ModuleInitializationLevel level) {
	if (level != MODULE_INITIALIZATION_LEVEL_SCENE) {
		return;
	}
	ClassDB::register_class<godot::SteamAPI>();
	ClassDB::register_class<godot::SteamID>();
	ClassDB::register_class<godot::SteamLeaderboard>();
	ClassDB::register_class<godot::SteamLeaderboardFindResult>();
	ClassDB::register_class<godot::SteamLeaderboardScoreUploaded>();
	ClassDB::register_class<godot::SteamLeaderboardEntry>();
	ClassDB::register_class<godot::SteamLeaderboardEntries>();
	ClassDB::register_class<godot::SteamLeaderboardScoresDownloaded>();
	ClassDB::register_class<godot::SteamCallback>();
	ClassDB::register_class<godot::SteamUser>();
	ClassDB::register_class<godot::SteamUserStats>();
	ClassDB::register_class<godot::SteamFriends>();
	ClassDB::register_class<godot::SteamUtils>();
	ClassDB::register_class<godot::SteamApps>();
}

void uninitialize_steam_bridge_module(ModuleInitializationLevel level) {
	if (level != MODULE_INITIALIZATION_LEVEL_SCENE) {
		return;
	}
}

extern "C" GDExtensionBool GDE_EXPORT steam_bridge_library_init(
		GDExtensionInterfaceGetProcAddress get_proc_address,
		const GDExtensionClassLibraryPtr library,
		GDExtensionInitialization *initialization) {
	GDExtensionBinding::InitObject init_object(get_proc_address, library, initialization);
	init_object.register_initializer(initialize_steam_bridge_module);
	init_object.register_terminator(uninitialize_steam_bridge_module);
	init_object.set_minimum_library_initialization_level(MODULE_INITIALIZATION_LEVEL_SCENE);
	return init_object.init();
}

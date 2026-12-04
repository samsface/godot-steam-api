#pragma once

#include <steam/steam_api.h>

#include <godot_cpp/classes/ref_counted.hpp>
#include <godot_cpp/classes/ref.hpp>
#include <godot_cpp/variant/array.hpp>
#include <godot_cpp/variant/packed_int32_array.hpp>
#include <godot_cpp/variant/string.hpp>

#include <memory>
#include <vector>

namespace godot {

class SteamID : public RefCounted {
	GDCLASS(SteamID, RefCounted)
	CSteamID id_;
public:
	static Ref<SteamID> make(CSteamID id);
	const CSteamID &get() const { return id_; }
	int64_t get_account_id() const;
	int64_t get_static_account_key() const;
	int64_t convert_to_uint64() const;
protected: static void _bind_methods();
};

class SteamLeaderboard : public RefCounted {
	GDCLASS(SteamLeaderboard, RefCounted)
	SteamLeaderboard_t handle_ = 0;
public:
	static Ref<SteamLeaderboard> make(SteamLeaderboard_t handle);
	SteamLeaderboard_t get() const { return handle_; }
protected: static void _bind_methods();
};

class SteamLeaderboardEntries : public RefCounted {
	GDCLASS(SteamLeaderboardEntries, RefCounted)
	SteamLeaderboardEntries_t handle_ = 0;
public:
	static Ref<SteamLeaderboardEntries> make(SteamLeaderboardEntries_t handle);
	SteamLeaderboardEntries_t get() const { return handle_; }
protected: static void _bind_methods();
};

class SteamLeaderboardFindResult : public RefCounted {
	GDCLASS(SteamLeaderboardFindResult, RefCounted)
	LeaderboardFindResult_t data_{};
public:
	static Ref<SteamLeaderboardFindResult> make(const LeaderboardFindResult_t &data);
	bool get_leaderboard_found() const;
	Ref<SteamLeaderboard> get_leaderboard() const;
protected: static void _bind_methods();
};

class SteamLeaderboardScoreUploaded : public RefCounted {
	GDCLASS(SteamLeaderboardScoreUploaded, RefCounted)
	LeaderboardScoreUploaded_t data_{};
public:
	static Ref<SteamLeaderboardScoreUploaded> make(const LeaderboardScoreUploaded_t &data);
	bool get_success() const;
protected: static void _bind_methods();
};

class SteamLeaderboardScoresDownloaded : public RefCounted {
	GDCLASS(SteamLeaderboardScoresDownloaded, RefCounted)
	LeaderboardScoresDownloaded_t data_{};
public:
	static Ref<SteamLeaderboardScoresDownloaded> make(const LeaderboardScoresDownloaded_t &data);
	int get_entry_count() const;
	Ref<SteamLeaderboardEntries> get_entries() const;
protected: static void _bind_methods();
};

class SteamLeaderboardEntry : public RefCounted {
	GDCLASS(SteamLeaderboardEntry, RefCounted)
	LeaderboardEntry_t data_{};
	std::vector<int32_t> details_;
public:
	static Ref<SteamLeaderboardEntry> make(const LeaderboardEntry_t &data, std::vector<int32_t> details);
	Ref<SteamID> get_steam_id_user() const;
	int get_global_rank() const;
	int get_score() const;
	PackedInt32Array get_details() const;
protected: static void _bind_methods();
};

class SteamCallback : public RefCounted {
	GDCLASS(SteamCallback, RefCounted)

	// This base is public solely so the internal CCallResult holder can derive
	// from it while keeping the concrete Steam callback types private to .cpp.
	public:
	struct CallbackBase { virtual ~CallbackBase() = default; };
	private:
	std::unique_ptr<CallbackBase> callback_;
	static std::vector<Ref<SteamCallback>> keep_alive_;
	void release_keep_alive();
public:
	template <typename SteamType, typename ResultType>
	static Ref<SteamCallback> make(SteamAPICall_t call);
	void complete(const Variant &result);
protected: static void _bind_methods();
};

class SteamAPI : public RefCounted {
	GDCLASS(SteamAPI, RefCounted)
	bool initialized_ = false;
public:
	~SteamAPI() override;
	bool restart_app_if_necessary(int app_id);
	bool init();
	bool is_init() const;
	void run_callbacks();
	void shutdown();
protected: static void _bind_methods();
};

class SteamUser : public RefCounted {
	GDCLASS(SteamUser, RefCounted)
public:
	Ref<SteamID> get_steam_id() const;
protected: static void _bind_methods();
};

class SteamUserStats : public RefCounted {
	GDCLASS(SteamUserStats, RefCounted)
public:
	bool set_stati(const String &name, int value);
	bool set_statf(const String &name, float value);
	Array get_stati(const String &name) const;
	Array get_statf(const String &name) const;
	bool set_achievement(const String &name);
	bool clear_achievement(const String &name);
	bool get_achievement(const String &name) const;
	int get_num_achievements() const;
	String get_achievement_name(int index) const;
	bool indicate_achievement_progress(const String &name, int current, int maximum) const;
	bool request_current_stats();
	bool reset_all_stats(bool achievements_too);
	bool store_stats();
	Ref<SteamCallback> find_leaderboard(const String &name);
	Ref<SteamCallback> find_or_create_leaderboard(const String &name, int sort_method, int display_type);
	Ref<SteamCallback> upload_leaderboard_score(const Ref<SteamLeaderboard> &leaderboard, int method, int score, const PackedInt32Array &details);
	Ref<SteamCallback> download_leaderboard_entries(const Ref<SteamLeaderboard> &leaderboard, int request, int begin, int end);
	Ref<SteamLeaderboardEntry> get_downloaded_leaderboard_entry(const Ref<SteamLeaderboardEntries> &entries, int index, int max_details);
	int get_leaderboard_entry_count(const Ref<SteamLeaderboard> &leaderboard) const;
protected: static void _bind_methods();
};

class SteamFriends : public RefCounted {
	GDCLASS(SteamFriends, RefCounted)
	STEAM_CALLBACK(SteamFriends, on_game_overlay_activated, GameOverlayActivated_t);
public:
	bool request_user_information(const Ref<SteamID> &user, bool require_name_only);
	String get_friend_persona_name(const Ref<SteamID> &user) const;
	void activate_game_overlay(const String &dialog);
	void activate_game_overlay_to_web_page(const String &url);
	void activate_game_overlay_to_store(int app_id, int where);
	bool set_rich_presence(const String &key, const String &value);
	void clear_rich_presence();
	String get_persona_name() const;
protected: static void _bind_methods();
};

class SteamUtils : public RefCounted {
	GDCLASS(SteamUtils, RefCounted)
public:
	int get_app_id() const;
	bool is_running_on_steam_deck() const;
protected: static void _bind_methods();
};

class SteamApps : public RefCounted {
	GDCLASS(SteamApps, RefCounted)
public:
	String get_current_game_language() const;
	String get_available_game_languages() const;
	bool is_subscribed_app(int app_id) const;
protected: static void _bind_methods();
};

} // namespace godot

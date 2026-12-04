#include "steam_api_gd.h"

#include <godot_cpp/core/class_db.hpp>

#include <algorithm>
#include <string>

namespace godot {

namespace {
std::string utf8(const String &value) {
	const CharString chars = value.utf8();
	return std::string(chars.get_data());
}
}

Ref<SteamID> SteamID::make(CSteamID id) { Ref<SteamID> result; result.instantiate(); result->id_ = id; return result; }
int64_t SteamID::get_account_id() const { return id_.GetAccountID(); }
int64_t SteamID::get_static_account_key() const { return id_.GetStaticAccountKey(); }
int64_t SteamID::convert_to_uint64() const { return static_cast<int64_t>(id_.ConvertToUint64()); }
void SteamID::_bind_methods() { ClassDB::bind_method(D_METHOD("get_account_id"), &SteamID::get_account_id); ClassDB::bind_method(D_METHOD("get_static_account_key"), &SteamID::get_static_account_key); ClassDB::bind_method(D_METHOD("convert_to_uint64"), &SteamID::convert_to_uint64); }

Ref<SteamLeaderboard> SteamLeaderboard::make(SteamLeaderboard_t handle) { Ref<SteamLeaderboard> result; result.instantiate(); result->handle_ = handle; return result; }
void SteamLeaderboard::_bind_methods() {}
Ref<SteamLeaderboardEntries> SteamLeaderboardEntries::make(SteamLeaderboardEntries_t handle) { Ref<SteamLeaderboardEntries> result; result.instantiate(); result->handle_ = handle; return result; }
void SteamLeaderboardEntries::_bind_methods() {}

Ref<SteamLeaderboardFindResult> SteamLeaderboardFindResult::make(const LeaderboardFindResult_t &data) { Ref<SteamLeaderboardFindResult> result; result.instantiate(); result->data_ = data; return result; }
bool SteamLeaderboardFindResult::get_leaderboard_found() const { return data_.m_bLeaderboardFound; }
Ref<SteamLeaderboard> SteamLeaderboardFindResult::get_leaderboard() const { return SteamLeaderboard::make(data_.m_hSteamLeaderboard); }
void SteamLeaderboardFindResult::_bind_methods() { ClassDB::bind_method(D_METHOD("get_leaderboard_found"), &SteamLeaderboardFindResult::get_leaderboard_found); ClassDB::bind_method(D_METHOD("get_leaderboard"), &SteamLeaderboardFindResult::get_leaderboard); }

Ref<SteamLeaderboardScoreUploaded> SteamLeaderboardScoreUploaded::make(const LeaderboardScoreUploaded_t &data) { Ref<SteamLeaderboardScoreUploaded> result; result.instantiate(); result->data_ = data; return result; }
bool SteamLeaderboardScoreUploaded::get_success() const { return data_.m_bSuccess; }
void SteamLeaderboardScoreUploaded::_bind_methods() { ClassDB::bind_method(D_METHOD("get_success"), &SteamLeaderboardScoreUploaded::get_success); }

Ref<SteamLeaderboardScoresDownloaded> SteamLeaderboardScoresDownloaded::make(const LeaderboardScoresDownloaded_t &data) { Ref<SteamLeaderboardScoresDownloaded> result; result.instantiate(); result->data_ = data; return result; }
int SteamLeaderboardScoresDownloaded::get_entry_count() const { return data_.m_cEntryCount; }
Ref<SteamLeaderboardEntries> SteamLeaderboardScoresDownloaded::get_entries() const { return SteamLeaderboardEntries::make(data_.m_hSteamLeaderboardEntries); }
void SteamLeaderboardScoresDownloaded::_bind_methods() { ClassDB::bind_method(D_METHOD("get_entry_count"), &SteamLeaderboardScoresDownloaded::get_entry_count); ClassDB::bind_method(D_METHOD("get_entries"), &SteamLeaderboardScoresDownloaded::get_entries); }

Ref<SteamLeaderboardEntry> SteamLeaderboardEntry::make(const LeaderboardEntry_t &data, std::vector<int32_t> details) { Ref<SteamLeaderboardEntry> result; result.instantiate(); result->data_ = data; result->details_ = std::move(details); return result; }
Ref<SteamID> SteamLeaderboardEntry::get_steam_id_user() const { return SteamID::make(data_.m_steamIDUser); }
int SteamLeaderboardEntry::get_global_rank() const { return data_.m_nGlobalRank; }
int SteamLeaderboardEntry::get_score() const { return data_.m_nScore; }
PackedInt32Array SteamLeaderboardEntry::get_details() const { PackedInt32Array output; output.resize(static_cast<int64_t>(details_.size())); for (int i = 0; i < output.size(); ++i) output.set(i, details_[i]); return output; }
void SteamLeaderboardEntry::_bind_methods() { ClassDB::bind_method(D_METHOD("get_steam_id_user"), &SteamLeaderboardEntry::get_steam_id_user); ClassDB::bind_method(D_METHOD("get_global_rank"), &SteamLeaderboardEntry::get_global_rank); ClassDB::bind_method(D_METHOD("get_score"), &SteamLeaderboardEntry::get_score); ClassDB::bind_method(D_METHOD("get_details"), &SteamLeaderboardEntry::get_details); }

std::vector<Ref<SteamCallback>> SteamCallback::keep_alive_;
template <typename SteamType, typename ResultType> struct SteamCallResult final : SteamCallback::CallbackBase {
	CCallResult<SteamCallResult, SteamType> call_result;
	Ref<SteamCallback> parent;
	explicit SteamCallResult(const Ref<SteamCallback> &owner) : parent(owner) {}
	void on_result(SteamType *data, bool failed) { parent->complete(failed || !data ? Variant() : Variant(ResultType::make(*data))); }
};
template <typename SteamType, typename ResultType> Ref<SteamCallback> SteamCallback::make(SteamAPICall_t call) {
	Ref<SteamCallback> result; result.instantiate();
	auto callback = std::make_unique<SteamCallResult<SteamType, ResultType>>(result);
	callback->call_result.Set(call, callback.get(), &SteamCallResult<SteamType, ResultType>::on_result);
	result->callback_ = std::move(callback); keep_alive_.push_back(result); return result;
}
void SteamCallback::release_keep_alive() { keep_alive_.erase(std::remove_if(keep_alive_.begin(), keep_alive_.end(), [this](const Ref<SteamCallback> &item) { return item.ptr() == this; }), keep_alive_.end()); }
void SteamCallback::complete(const Variant &result) { emit_signal("done", result); release_keep_alive(); }
void SteamCallback::_bind_methods() { ADD_SIGNAL(MethodInfo("done", PropertyInfo(Variant::OBJECT, "result"))); }

SteamAPI::~SteamAPI() { shutdown(); }
bool SteamAPI::restart_app_if_necessary(int app_id) { return SteamAPI_RestartAppIfNecessary(static_cast<AppId_t>(app_id)); }
bool SteamAPI::init() { initialized_ = SteamAPI_Init(); return initialized_; }
bool SteamAPI::is_init() const { return initialized_; }
void SteamAPI::run_callbacks() { if (initialized_) SteamAPI_RunCallbacks(); }
void SteamAPI::shutdown() { if (initialized_) SteamAPI_Shutdown(); initialized_ = false; }
void SteamAPI::_bind_methods() { ClassDB::bind_method(D_METHOD("restart_app_if_necessary", "app_id"), &SteamAPI::restart_app_if_necessary); ClassDB::bind_method(D_METHOD("init"), &SteamAPI::init); ClassDB::bind_method(D_METHOD("is_init"), &SteamAPI::is_init); ClassDB::bind_method(D_METHOD("run_callbacks"), &SteamAPI::run_callbacks); ClassDB::bind_method(D_METHOD("shutdown"), &SteamAPI::shutdown); }

Ref<SteamID> SteamUser::get_steam_id() const { return ::SteamUser() ? SteamID::make(::SteamUser()->GetSteamID()) : Ref<SteamID>(); }
void SteamUser::_bind_methods() { ClassDB::bind_method(D_METHOD("get_steam_id"), &SteamUser::get_steam_id); }

bool SteamUserStats::set_stati(const String &name, int value) { return ::SteamUserStats() && ::SteamUserStats()->SetStat(utf8(name).c_str(), value); }
bool SteamUserStats::set_statf(const String &name, float value) { return ::SteamUserStats() && ::SteamUserStats()->SetStat(utf8(name).c_str(), value); }
Array SteamUserStats::get_stati(const String &name) const { Array result; int value = 0; const bool found = ::SteamUserStats() && ::SteamUserStats()->GetStat(utf8(name).c_str(), &value); result.push_back(found); if (found) result.push_back(value); return result; }
Array SteamUserStats::get_statf(const String &name) const { Array result; float value = 0; const bool found = ::SteamUserStats() && ::SteamUserStats()->GetStat(utf8(name).c_str(), &value); result.push_back(found); if (found) result.push_back(value); return result; }
bool SteamUserStats::set_achievement(const String &name) { return ::SteamUserStats() && ::SteamUserStats()->SetAchievement(utf8(name).c_str()); }
bool SteamUserStats::clear_achievement(const String &name) { return ::SteamUserStats() && ::SteamUserStats()->ClearAchievement(utf8(name).c_str()); }
bool SteamUserStats::get_achievement(const String &name) const { bool unlocked = false; return ::SteamUserStats() && ::SteamUserStats()->GetAchievement(utf8(name).c_str(), &unlocked) && unlocked; }
int SteamUserStats::get_num_achievements() const { return ::SteamUserStats() ? ::SteamUserStats()->GetNumAchievements() : 0; }
String SteamUserStats::get_achievement_name(int index) const { return ::SteamUserStats() ? String(::SteamUserStats()->GetAchievementName(index)) : String(); }
bool SteamUserStats::indicate_achievement_progress(const String &name, int current, int maximum) const { return ::SteamUserStats() && ::SteamUserStats()->IndicateAchievementProgress(utf8(name).c_str(), current, maximum); }
bool SteamUserStats::request_current_stats() { return ::SteamUserStats() && ::SteamUserStats()->RequestCurrentStats(); }
bool SteamUserStats::reset_all_stats(bool achievements_too) { return ::SteamUserStats() && ::SteamUserStats()->ResetAllStats(achievements_too); }
bool SteamUserStats::store_stats() { return ::SteamUserStats() && ::SteamUserStats()->StoreStats(); }
Ref<SteamCallback> SteamUserStats::find_leaderboard(const String &name) { return ::SteamUserStats() ? SteamCallback::make<LeaderboardFindResult_t, SteamLeaderboardFindResult>(::SteamUserStats()->FindLeaderboard(utf8(name).c_str())) : Ref<SteamCallback>(); }
Ref<SteamCallback> SteamUserStats::find_or_create_leaderboard(const String &name, int sort_method, int display_type) { return ::SteamUserStats() ? SteamCallback::make<LeaderboardFindResult_t, SteamLeaderboardFindResult>(::SteamUserStats()->FindOrCreateLeaderboard(utf8(name).c_str(), static_cast<ELeaderboardSortMethod>(sort_method), static_cast<ELeaderboardDisplayType>(display_type))) : Ref<SteamCallback>(); }
Ref<SteamCallback> SteamUserStats::upload_leaderboard_score(const Ref<SteamLeaderboard> &leaderboard, int method, int score, const PackedInt32Array &details) { if (!::SteamUserStats() || leaderboard.is_null()) return {}; std::vector<int32_t> copy(details.size()); for (int i = 0; i < details.size(); ++i) copy[i] = details[i]; return SteamCallback::make<LeaderboardScoreUploaded_t, SteamLeaderboardScoreUploaded>(::SteamUserStats()->UploadLeaderboardScore(leaderboard->get(), static_cast<ELeaderboardUploadScoreMethod>(method), score, copy.empty() ? nullptr : copy.data(), static_cast<int>(copy.size()))); }
Ref<SteamCallback> SteamUserStats::download_leaderboard_entries(const Ref<SteamLeaderboard> &leaderboard, int request, int begin, int end) { return ::SteamUserStats() && leaderboard.is_valid() ? SteamCallback::make<LeaderboardScoresDownloaded_t, SteamLeaderboardScoresDownloaded>(::SteamUserStats()->DownloadLeaderboardEntries(leaderboard->get(), static_cast<ELeaderboardDataRequest>(request), begin, end)) : Ref<SteamCallback>(); }
Ref<SteamLeaderboardEntry> SteamUserStats::get_downloaded_leaderboard_entry(const Ref<SteamLeaderboardEntries> &entries, int index, int max_details) { if (!::SteamUserStats() || entries.is_null() || max_details < 0) return {}; LeaderboardEntry_t entry{}; std::vector<int32_t> details(max_details); if (!::SteamUserStats()->GetDownloadedLeaderboardEntry(entries->get(), index, &entry, details.empty() ? nullptr : details.data(), max_details)) return {}; return SteamLeaderboardEntry::make(entry, std::move(details)); }
int SteamUserStats::get_leaderboard_entry_count(const Ref<SteamLeaderboard> &leaderboard) const { return ::SteamUserStats() && leaderboard.is_valid() ? ::SteamUserStats()->GetLeaderboardEntryCount(leaderboard->get()) : -1; }
void SteamUserStats::_bind_methods() {
	ClassDB::bind_method(D_METHOD("set_stati", "name", "value"), &SteamUserStats::set_stati); ClassDB::bind_method(D_METHOD("set_statf", "name", "value"), &SteamUserStats::set_statf); ClassDB::bind_method(D_METHOD("get_stati", "name"), &SteamUserStats::get_stati); ClassDB::bind_method(D_METHOD("get_statf", "name"), &SteamUserStats::get_statf); ClassDB::bind_method(D_METHOD("set_achievement", "name"), &SteamUserStats::set_achievement); ClassDB::bind_method(D_METHOD("clear_achievement", "name"), &SteamUserStats::clear_achievement); ClassDB::bind_method(D_METHOD("get_achievement", "name"), &SteamUserStats::get_achievement); ClassDB::bind_method(D_METHOD("get_num_achievements"), &SteamUserStats::get_num_achievements); ClassDB::bind_method(D_METHOD("get_achievement_name", "index"), &SteamUserStats::get_achievement_name); ClassDB::bind_method(D_METHOD("indicate_achievement_progress", "name", "current", "maximum"), &SteamUserStats::indicate_achievement_progress); ClassDB::bind_method(D_METHOD("request_current_stats"), &SteamUserStats::request_current_stats); ClassDB::bind_method(D_METHOD("reset_all_stats", "achievements_too"), &SteamUserStats::reset_all_stats); ClassDB::bind_method(D_METHOD("store_stats"), &SteamUserStats::store_stats); ClassDB::bind_method(D_METHOD("find_leaderboard", "name"), &SteamUserStats::find_leaderboard); ClassDB::bind_method(D_METHOD("find_or_create_leaderboard", "name", "sort_method", "display_type"), &SteamUserStats::find_or_create_leaderboard); ClassDB::bind_method(D_METHOD("upload_leaderboard_score", "leaderboard", "method", "score", "details"), &SteamUserStats::upload_leaderboard_score); ClassDB::bind_method(D_METHOD("download_leaderboard_entries", "leaderboard", "request", "begin", "end"), &SteamUserStats::download_leaderboard_entries); ClassDB::bind_method(D_METHOD("get_downloaded_leaderboard_entry", "entries", "index", "max_details"), &SteamUserStats::get_downloaded_leaderboard_entry); ClassDB::bind_method(D_METHOD("get_leaderboard_entry_count", "leaderboard"), &SteamUserStats::get_leaderboard_entry_count);
}

bool SteamFriends::request_user_information(const Ref<SteamID> &user, bool require_name_only) { return ::SteamFriends() && user.is_valid() && ::SteamFriends()->RequestUserInformation(user->get(), require_name_only); }
String SteamFriends::get_friend_persona_name(const Ref<SteamID> &user) const { return ::SteamFriends() && user.is_valid() ? String(::SteamFriends()->GetFriendPersonaName(user->get())) : String(); }
void SteamFriends::activate_game_overlay(const String &dialog) { if (::SteamFriends()) ::SteamFriends()->ActivateGameOverlay(utf8(dialog).c_str()); }
void SteamFriends::activate_game_overlay_to_web_page(const String &url) { if (::SteamFriends()) ::SteamFriends()->ActivateGameOverlayToWebPage(utf8(url).c_str()); }
void SteamFriends::activate_game_overlay_to_store(int app_id, int where) { if (::SteamFriends()) ::SteamFriends()->ActivateGameOverlayToStore(app_id, static_cast<EOverlayToStoreFlag>(where)); }
bool SteamFriends::set_rich_presence(const String &key, const String &value) { return ::SteamFriends() && ::SteamFriends()->SetRichPresence(utf8(key).c_str(), utf8(value).c_str()); }
void SteamFriends::clear_rich_presence() { if (::SteamFriends()) ::SteamFriends()->ClearRichPresence(); }
String SteamFriends::get_persona_name() const { return ::SteamFriends() ? String(::SteamFriends()->GetPersonaName()) : String(); }
void SteamFriends::on_game_overlay_activated(GameOverlayActivated_t *callback) { if (callback) emit_signal("game_overlay_activated", static_cast<bool>(callback->m_bActive)); }
void SteamFriends::_bind_methods() { ClassDB::bind_method(D_METHOD("request_user_information", "user", "require_name_only"), &SteamFriends::request_user_information); ClassDB::bind_method(D_METHOD("get_friend_persona_name", "user"), &SteamFriends::get_friend_persona_name); ClassDB::bind_method(D_METHOD("activate_game_overlay", "dialog"), &SteamFriends::activate_game_overlay); ClassDB::bind_method(D_METHOD("activate_game_overlay_to_web_page", "url"), &SteamFriends::activate_game_overlay_to_web_page); ClassDB::bind_method(D_METHOD("activate_game_overlay_to_store", "app_id", "where"), &SteamFriends::activate_game_overlay_to_store); ClassDB::bind_method(D_METHOD("set_rich_presence", "key", "value"), &SteamFriends::set_rich_presence); ClassDB::bind_method(D_METHOD("clear_rich_presence"), &SteamFriends::clear_rich_presence); ClassDB::bind_method(D_METHOD("get_persona_name"), &SteamFriends::get_persona_name); ADD_SIGNAL(MethodInfo("game_overlay_activated", PropertyInfo(Variant::BOOL, "active"))); }

int SteamUtils::get_app_id() const { return ::SteamUtils() ? static_cast<int>(::SteamUtils()->GetAppID()) : 0; }
bool SteamUtils::is_running_on_steam_deck() const { return ::SteamUtils() && ::SteamUtils()->IsSteamRunningOnSteamDeck(); }
void SteamUtils::_bind_methods() { ClassDB::bind_method(D_METHOD("get_app_id"), &SteamUtils::get_app_id); ClassDB::bind_method(D_METHOD("is_running_on_steam_deck"), &SteamUtils::is_running_on_steam_deck); }

String SteamApps::get_current_game_language() const { return ::SteamApps() ? String(::SteamApps()->GetCurrentGameLanguage()) : String(); }
String SteamApps::get_available_game_languages() const { return ::SteamApps() ? String(::SteamApps()->GetAvailableGameLanguages()) : String(); }
bool SteamApps::is_subscribed_app(int app_id) const { return ::SteamApps() && ::SteamApps()->BIsSubscribedApp(static_cast<AppId_t>(app_id)); }
void SteamApps::_bind_methods() { ClassDB::bind_method(D_METHOD("get_current_game_language"), &SteamApps::get_current_game_language); ClassDB::bind_method(D_METHOD("get_available_game_languages"), &SteamApps::get_available_game_languages); ClassDB::bind_method(D_METHOD("is_subscribed_app", "app_id"), &SteamApps::is_subscribed_app); }

} // namespace godot

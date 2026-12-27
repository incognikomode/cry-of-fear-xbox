// No Steam on the Xbox: the game tests these for NULL and skips stats and groups.
class ISteamUserStats; class ISteamFriends;
extern "C" bool SteamAPI_Init() { return false; }
extern "C" ISteamUserStats *SteamUserStats() { return 0; }
extern "C" ISteamFriends *SteamFriends() { return 0; }

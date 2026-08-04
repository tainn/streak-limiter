#include "bzfsAPI.h"
#include <unordered_map>
#include <string>
#include <cstdlib>
#include <cctype>

namespace {
  class StreakLimiter : public bz_Plugin {
  public:
    const char *Name() override;

    void Init(const char *config) override;

    void Cleanup() override;

    void Event(bz_EventData *eventData) override;

  private:
    bool limitKill = false;
    bool limitDeath = false;
    int maxKillStreak = 0;
    int maxDeathStreak = 0;

    std::unordered_map<int, int> killStreaks;
    std::unordered_map<int, int> deathStreaks;
  };
}

BZ_PLUGIN(StreakLimiter)

const char *StreakLimiter::Name() {
  return "StreakLimiter 0.1.0";
}

void StreakLimiter::Init(const char *config) {
  Register(bz_ePlayerDieEvent);
  Register(bz_ePlayerJoinEvent);
  Register(bz_ePlayerPartEvent);

  if (!config || strlen(config) == 0) {
    return;
  }

  bz_APIStringList list;
  list.tokenize(config, ":");

  for (unsigned int i = 0; i < list.size(); i++) {
    const char *token = bz_trim(list.get(i).c_str());

    if (!token || strlen(token) < 2) {
      continue;
    }

    const char type = std::toupper(token[0]);
    const int value = std::atoi(token + 1);

    if (type == 'K') {
      limitKill = true;
      maxKillStreak = value;
    } else if (type == 'D') {
      limitDeath = true;
      maxDeathStreak = value;
    }
  }
}

void StreakLimiter::Cleanup() {
  Flush();
}

void StreakLimiter::Event(bz_EventData *eventData) {
  if (eventData->eventType == bz_ePlayerJoinEvent || eventData->eventType == bz_ePlayerPartEvent) {
    const auto *data = static_cast<bz_PlayerJoinPartEventData_V1 *>(eventData);
    if (!data) return;

    if (eventData->eventType == bz_ePlayerJoinEvent) {
      killStreaks[data->playerID] = 0;
      deathStreaks[data->playerID] = 0;
    } else {
      killStreaks.erase(data->playerID);
      deathStreaks.erase(data->playerID);
    }
    return;
  }

  if (eventData->eventType != bz_ePlayerDieEvent) {
    return;
  }

  const auto *data = static_cast<bz_PlayerDieEventData_V2 *>(eventData);
  if (!data) return;

  const int victimID = data->playerID;
  const int killerID = data->killerID;

  if (killerID < 0 || victimID < 0) {
    return;
  }

  if (killerID == victimID) {
    return;
  }

  if (data->killerTeam == data->team && data->killerTeam != eRogueTeam) {
    return;
  }

  killStreaks[killerID]++;
  deathStreaks[killerID] = 0;

  deathStreaks[victimID]++;
  killStreaks[victimID] = 0;

  const bool nullifyKill = (limitKill && killStreaks[killerID] > maxKillStreak);
  const bool nullifyDeath = (limitDeath && deathStreaks[victimID] > maxDeathStreak);

  if (!nullifyKill && !nullifyDeath) {
    return;
  }

  bz_incrementPlayerWins(killerID, -1);
  bz_incrementPlayerLosses(victimID, -1);

  const bz_eGameType gameType = bz_getGameType();
  if (gameType == eFFAGame || gameType == eOpenFFAGame) {
    bz_incrementTeamWins(data->killerTeam, -1);
    bz_incrementTeamLosses(data->team, -1);
  }

  if (nullifyKill) {
    const char *killerName = bz_getPlayerCallsign(killerID);
    bz_sendTextMessagef(BZ_SERVER, killerID, "%s reached the kill streak limit, K/D is unchanged!", killerName);
    bz_sendTextMessagef(BZ_SERVER, victimID, "%s reached the kill streak limit, K/D is unchanged!", killerName);
  }

  if (nullifyDeath) {
    const char *victimName = bz_getPlayerCallsign(victimID);
    bz_sendTextMessagef(BZ_SERVER, killerID, "%s reached the death streak limit, K/D is unchanged!", victimName);
    bz_sendTextMessagef(BZ_SERVER, victimID, "%s reached the death streak limit, K/D is unchanged!", victimName);
  }
}

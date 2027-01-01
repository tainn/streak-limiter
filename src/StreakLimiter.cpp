#include <algorithm>
#include <bzfsAPI.h>
#include <charconv>
#include <cstddef>
#include <optional>
#include <ranges>
#include <string>
#include <string_view>
#include <system_error>
#include <unordered_map>

namespace {
  struct Streaks {
    int kills = 0;
    int deaths = 0;
  };

  class StreakLimiter final : public bz_Plugin {
  public:
    const char *Name() override;

    void Init(const char *config) override;

    void Cleanup() override;

    void Event(bz_EventData *eventData) override;

  private:
    void setLimit(std::string_view limit);

    void onDeath(const bz_PlayerDieEventData_V1 &death);

    std::optional<int> maxKills;
    std::optional<int> maxDeaths;
    std::unordered_map<int, Streaks> streaks;
  };

  std::string_view trim(const std::string_view text) {
    const std::size_t start = std::min(text.find_first_not_of(' '), text.size());
    return text.substr(start, text.find_last_not_of(' ') + 1 - start);
  }

  std::optional<int> parseCount(const std::string_view text) {
    int count = 0;
    const auto [end, error] = std::from_chars(text.begin(), text.end(), count);

    if (error != std::errc{} || end != text.end() || count < 0) {
      return std::nullopt;
    }

    return count;
  }

  bool isExceeded(const std::optional<int> limit, const int streak) {
    return limit.has_value() && streak > *limit;
  }

  bool isKilledByPlayer(const bz_PlayerDieEventData_V1 &death) {
    return death.killerTeam != eNoTeam;
  }

  bool isTeamKill(const bz_PlayerDieEventData_V1 &death) {
    return death.killerTeam == death.team && death.team != eRogueTeam && bz_getGameType() != eOpenFFAGame;
  }

  void offsetTeamScores(const bz_PlayerDieEventData_V1 &death) {
    const bz_eGameType gameType = bz_getGameType();

    if (gameType != eFFAGame && gameType != eOpenFFAGame) {
      return;
    }

    if (death.killerTeam == death.team) {
      if (death.team != eRogueTeam) {
        bz_incrementTeamLosses(death.team, -2);
      }
      return;
    }

    if (death.killerTeam != eRogueTeam) {
      bz_incrementTeamWins(death.killerTeam, -1);
    }

    if (death.team != eRogueTeam) {
      bz_incrementTeamLosses(death.team, -1);
    }
  }

  void offsetScores(const bz_PlayerDieEventData_V1 &death) {
    bz_incrementPlayerWins(death.killerID, -1);
    bz_incrementPlayerLosses(death.playerID, -1);
    offsetTeamScores(death);
  }

  void announce(const bz_PlayerDieEventData_V1 &death, const int player, const std::string_view streak) {
    const std::string message = std::string{bz_getPlayerCallsign(player)}
                                    .append(" reached the ")
                                    .append(streak)
                                    .append(" streak limit, K/D is unchanged!");

    if (isKilledByPlayer(death)) {
      bz_sendTextMessage(BZ_SERVER, death.killerID, message.c_str());
    }

    bz_sendTextMessage(BZ_SERVER, death.playerID, message.c_str());
  }
}

BZ_PLUGIN(StreakLimiter)

const char *StreakLimiter::Name() {
  return PLUGIN_NAME;
}

void StreakLimiter::Init(const char *config) {
  for (const auto part : std::string_view{config} | std::views::split(':')) {
    if (const std::string_view limit = trim(std::string_view{part}); !limit.empty()) {
      setLimit(limit);
    }
  }

  Register(bz_ePlayerDieEvent);
  Register(bz_ePlayerJoinEvent);
  Register(bz_ePlayerPartEvent);
}

void StreakLimiter::Cleanup() {
  Flush();
}

void StreakLimiter::Event(bz_EventData *eventData) {
  if (const auto *death = dynamic_cast<const bz_PlayerDieEventData_V1 *>(eventData); death != nullptr) {
    onDeath(*death);
  } else if (const auto *player = dynamic_cast<const bz_PlayerJoinPartEventData_V1 *>(eventData); player != nullptr) {
    streaks.erase(player->playerID);
  }
}

void StreakLimiter::setLimit(const std::string_view limit) {
  const char type = limit.front();
  const std::optional<int> count = parseCount(trim(limit.substr(1)));

  if (count.has_value() && (type == 'K' || type == 'k')) {
    maxKills = count;
  } else if (count.has_value() && (type == 'D' || type == 'd')) {
    maxDeaths = count;
  } else {
    const std::string warning = std::string{PLUGIN_NAME}.append(": ignoring the invalid limit ").append(limit);
    bz_debugMessage(0, warning.c_str());
  }
}

void StreakLimiter::onDeath(const bz_PlayerDieEventData_V1 &death) {
  if (death.killerID == death.playerID || isTeamKill(death)) {
    return;
  }

  Streaks &victim = streaks[death.playerID];
  victim.kills = 0;
  ++victim.deaths;

  bool killsExceeded = false;

  if (isKilledByPlayer(death)) {
    Streaks &killer = streaks[death.killerID];
    killer.deaths = 0;
    ++killer.kills;
    killsExceeded = isExceeded(maxKills, killer.kills);
  }

  const bool deathsExceeded = isExceeded(maxDeaths, victim.deaths);

  if (killsExceeded || deathsExceeded) {
    offsetScores(death);
  }

  if (killsExceeded) {
    announce(death, death.killerID, "kill");
  }

  if (deathsExceeded) {
    announce(death, death.playerID, "death");
  }
}

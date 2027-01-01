#include "Harness.hpp"

#include <bzfsAPI.h>
#include <string>
#include <vector>

namespace {
  using harness::Bot;
  using harness::Message;
  using harness::Score;
  using harness::Steps;
  using harness::teamScore;
  using harness::Test;

  constexpr int WORLD = -1;

  void kill(const Bot &victim, const int killer) {
    victim.spawn();
    bz_killPlayer(victim.id(), false, killer);
  }

  Message announcement(const Bot &receiver, const std::string &player, const std::string &streak) {
    return {
        .from = BZ_SERVER,
        .to = receiver.id(),
        .team = eNoTeam,
        .text = player + " reached the " + streak + " streak limit, K/D is unchanged!",
    };
  }

  Steps limitsKills(Test *test) {
    const Bot red{"red", eRedTeam};
    const Bot green{"green", eGreenTeam};
    kill(green, red.id());
    co_yield {};
    test->expect(test->takeMessages().empty());

    kill(green, red.id());
    co_yield {};
    test->expect(red.score() == Score{.wins = 1, .losses = 0});
    test->expect(green.score() == Score{.wins = 0, .losses = 1});
    test->expect(teamScore(eRedTeam) == Score{.wins = 1, .losses = 0});
    test->expect(teamScore(eGreenTeam) == Score{.wins = 0, .losses = 1});
    test->expect(test->takeMessages() ==
                 std::vector{announcement(red, "red", "kill"), announcement(green, "red", "kill")});
  }

  Steps limitsDeaths(Test *test) {
    const Bot red{"red", eRedTeam};
    const Bot green{"green", eGreenTeam};
    const Bot blue{"blue", eBlueTeam};
    kill(green, red.id());
    kill(green, blue.id());
    co_yield {};

    test->expect(red.score() == Score{.wins = 1, .losses = 0});
    test->expect(blue.score() == Score{.wins = 0, .losses = 0});
    test->expect(green.score() == Score{.wins = 0, .losses = 1});
    test->expect(teamScore(eBlueTeam) == Score{.wins = 0, .losses = 0});
    test->expect(teamScore(eGreenTeam) == Score{.wins = 0, .losses = 1});
    test->expect(test->takeMessages() ==
                 std::vector{announcement(blue, "green", "death"), announcement(green, "green", "death")});
  }

  Steps endsStreaks(Test *test) {
    const Bot red{"red", eRedTeam};
    const Bot green{"green", eGreenTeam};

    for (int round = 0; round < 3; ++round) {
      kill(green, red.id());
      kill(red, green.id());
    }
    co_yield {};

    test->expect(red.score() == Score{.wins = 3, .losses = 3});
    test->expect(green.score() == Score{.wins = 3, .losses = 3});
    test->expect(test->takeMessages().empty());
  }

  Steps forgetsLeavingPlayers(Test *test) {
    const Bot red{"red", eRedTeam};

    for (int round = 0; round < 3; ++round) {
      const Bot green{"green", eGreenTeam};
      kill(red, green.id());
      co_yield {};
      test->expect(green.score() == Score{.wins = 1, .losses = 0});
    }

    test->expect(test->takeMessages().empty());
  }

  Steps limitsDeathsByWorld(Test *test) {
    const Bot red{"red", eRedTeam};
    kill(red, WORLD);
    kill(red, WORLD);
    co_yield {};

    test->expect(red.score() == Score{.wins = 0, .losses = 1});
    test->expect(teamScore(eRedTeam) == Score{.wins = 0, .losses = 1});
    test->expect(test->takeMessages() == std::vector{announcement(red, "red", "death")});
  }

  Steps allowsKillsByWorld(Test *test) {
    const Bot red{"red", eRedTeam};
    kill(red, WORLD);
    kill(red, WORLD);
    co_yield {};

    test->expect(red.score() == Score{.wins = 0, .losses = 2});
    test->expect(teamScore(eRedTeam) == Score{.wins = 0, .losses = 2});
    test->expect(test->takeMessages().empty());
  }

  Steps keepsRogueTeamAtZero(Test *test) {
    const Bot rogue{"rogue", eRogueTeam};
    const Bot other{"other", eRogueTeam};
    const Bot red{"red", eRedTeam};
    kill(other, rogue.id());
    kill(red, rogue.id());
    kill(rogue, red.id());
    co_yield {};

    test->expect(rogue.score() == Score{.wins = 0, .losses = 0});
    test->expect(red.score() == Score{.wins = 0, .losses = 0});
    test->expect(teamScore(eRogueTeam) == Score{.wins = 0, .losses = 0});
    test->expect(teamScore(eRedTeam) == Score{.wins = 0, .losses = 0});
  }

  Steps allowsTeamKills(Test *test) {
    const Bot red{"red", eRedTeam};
    const Bot mate{"mate", eRedTeam};
    kill(mate, red.id());
    co_yield {};

    test->expect(mate.score() == Score{.wins = 0, .losses = 1});
    test->expect(test->takeMessages().empty());
  }

  Steps allowsSuicides(Test *test) {
    const Bot red{"red", eRedTeam};
    kill(red, red.id());
    co_yield {};

    test->expect(red.score() == Score{.wins = 0, .losses = 1});
    test->expect(test->takeMessages().empty());
  }

  Steps limitsTeammatesInOpenGames(Test *test) {
    const Bot red{"red", eRedTeam};
    const Bot mate{"mate", eRedTeam};
    const Bot green{"green", eGreenTeam};
    kill(mate, red.id());
    kill(green, red.id());
    co_yield {};

    test->expect(red.score() == Score{.wins = 0, .losses = 0});
    test->expect(mate.score() == Score{.wins = 0, .losses = 0});
    test->expect(green.score() == Score{.wins = 0, .losses = 0});
    test->expect(teamScore(eRedTeam) == Score{.wins = 0, .losses = 0});
    test->expect(teamScore(eGreenTeam) == Score{.wins = 0, .losses = 0});
  }

  Steps keepsTeamScoresOfCaptures(Test *test) {
    const Bot red{"red", eRedTeam};
    const Bot green{"green", eGreenTeam};
    kill(green, red.id());
    co_yield {};

    test->expect(red.score() == Score{.wins = 0, .losses = 0});
    test->expect(green.score() == Score{.wins = 0, .losses = 0});
    test->expect(teamScore(eRedTeam) == Score{.wins = 0, .losses = 0});
    test->expect(teamScore(eGreenTeam) == Score{.wins = 0, .losses = 0});
  }

  Steps countsEverything(Test *test) {
    const Bot red{"red", eRedTeam};
    const Bot green{"green", eGreenTeam};
    kill(green, red.id());
    kill(green, red.id());
    co_yield {};

    test->expect(red.score() == Score{.wins = 2, .losses = 0});
    test->expect(green.score() == Score{.wins = 0, .losses = 2});
    test->expect(test->takeMessages().empty());
  }

  class StreakLimiterTest final : public Test {
  public:
    StreakLimiterTest()
        : Test{{
              {"limits-kills", limitsKills},
              {"limits-deaths", limitsDeaths},
              {"ends-streaks", endsStreaks},
              {"forgets-leaving-players", forgetsLeavingPlayers},
              {"limits-deaths-by-world", limitsDeathsByWorld},
              {"allows-kills-by-world", allowsKillsByWorld},
              {"keeps-rogue-team-at-zero", keepsRogueTeamAtZero},
              {"allows-team-kills", allowsTeamKills},
              {"allows-suicides", allowsSuicides},
              {"limits-teammates-in-open-games", limitsTeammatesInOpenGames},
              {"keeps-team-scores-of-captures", keepsTeamScoresOfCaptures},
              {"is-off-without-config", countsEverything},
              {"ignores-invalid-limits", countsEverything},
              {"ignores-other-events", harness::ignoresOtherEvents},
          }} {
    }
  };
}

BZ_PLUGIN(StreakLimiterTest)

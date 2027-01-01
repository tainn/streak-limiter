# streak-limiter

Plugin to limit `K/D` streaks

```sh
-loadplugin StreakLimiter.so,K20:D5
```

- `K20` limits kill streaks to `20` kills, and `D5` limits death streaks to `5` deaths
- either one can be left out, and a limit of `0` is exceeded by every kill or death
- limits that are not valid are ignored, with a message in the log of the server

## Scores

A kill beyond the kill limit of the killer, or the death limit of the victim, leaves the `K/D` of both unchanged. In free-for-all modes, the same goes for the scores of their teams. Both players are told which limit was reached

## Streaks

- a kill streak ends with a death, a death streak ends with a kill, and both end when the player leaves
- deaths caused by the server, such as by world weapons, count toward death streaks
- self-kills and team kills neither count toward streaks nor end them
- rogues have no team, and neither do players in open free-for-all, so their kills always count

## Install

Made for BZFlag 2.4.32 on x86-64 Linux

- download `StreakLimiter.so` from the [latest release](https://github.com/tainn/streak-limiter/releases/latest), or build it
- pass its path to `-loadplugin`, either as an argument of `bzfs` or in its configuration file

## Build

Requires only Docker and [just](https://just.systems)

```sh
just build
```

The plugin ends up in `plugins`, after its tests have passed in a real server. Run `just check` for the linters and all tests

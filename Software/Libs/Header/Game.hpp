/**
 ******************************************************************************
 * @file    Game.hpp
 * @brief   A life count for two to four players: the totals, the change still
 *          being keyed in, a short log of the changes that are done, and, in
 *          games that start at 40, the commander damage each player has taken.
 ******************************************************************************
 *
 * Header-only and free of the GUI and the kernel, so the GUI, the service and
 * the unit tests all use the same code.
 *
 * A run of presses on one player's buttons is one change: the total moves at
 * once, and the run's sum is shown beside it until that player's buttons have
 * been left alone for kCommitTicks. Then the change is committed: it goes to
 * the top of that player's log, with the total it left.
 *
 * Commander damage is kept per pair of players: who took it, and whose
 * commander dealt it. Damage is life lost too, so it moves the total as well,
 * as one more change in that player's run.
 */

#ifndef GAME_HPP
#define GAME_HPP

#include <cstdint>

namespace ManaLife {

/** @brief The five colours a player can take. */
enum Mana : uint8_t {
    WHITE = 0,
    BLUE,
    BLACK,
    RED,
    GREEN,
    MANA_COUNT
};

constexpr uint8_t kMinPlayers  = 2;
constexpr uint8_t kMaxPlayers  = 4;
constexpr uint8_t kLogSize     = 6;     ///< Changes kept per player; the screen shows the newest few
constexpr int16_t kMaxLife     = 999;   ///< Three digits fit each player's part of the screen
constexpr int16_t kMinLife     = -99;
constexpr uint8_t kMaxCommander    = 99;
constexpr uint8_t kCommanderLethal = 21;    ///< This much from one commander loses the game
constexpr uint8_t kCommanderLife   = 40;    ///< Games that start here count commander damage
constexpr uint8_t kVersion     = 3;     ///< Bumped whenever GameState's layout changes

/** @brief The starting totals offered: standard, two-headed/brawl, commander. */
constexpr uint8_t kStartLives[] = { 20, 30, 40 };
constexpr uint8_t kStartLifeCount = sizeof(kStartLives) / sizeof(kStartLives[0]);

/** @brief One committed change: by how much, and the total it left. */
struct LogEntry {
    int16_t delta;
    int16_t after;
};

/**
 * @brief Everything worth keeping between runs of the app.
 *
 * Plain data, so the service can write it to a file as it is and send it in a
 * message. The change being keyed in is not here: it is committed before the
 * state is saved.
 */
struct GameState {
    uint8_t  version;
    uint8_t  startLife;             ///< Setting for the next game: one of kStartLives
    uint8_t  players;               ///< Setting for the next game: kMinPlayers..kMaxPlayers
    uint8_t  gameLife;              ///< What this game started at
    uint8_t  gamePlayers;           ///< Players in this game
    uint8_t  mana[kMaxPlayers];     ///< Mana, per player
    int16_t  life[kMaxPlayers];
    uint8_t  logCount[kMaxPlayers]; ///< Entries in use per player, newest first
    LogEntry log[kMaxPlayers][kLogSize];
    uint8_t  commander[kMaxPlayers][kMaxPlayers];  ///< [took it][dealt it]
};

class Game {
public:
    /** Ticks without a press before a player's change is committed (10 ticks a second). */
    static constexpr uint16_t kCommitTicks = 25;

    Game()
    {
        mState.version   = kVersion;
        mState.startLife = kStartLives[0];
        mState.players   = kMinPlayers;
        mState.mana[0]   = RED;
        mState.mana[1]   = BLUE;
        mState.mana[2]   = GREEN;
        mState.mana[3]   = WHITE;
        newGame();
    }

    /** @brief True if @p s looks like a state this build wrote: right version, values in range. */
    static bool isValid(const GameState &s)
    {
        if (s.version != kVersion || !isStartLife(s.startLife) || !isStartLife(s.gameLife)
            || !isPlayers(s.players) || !isPlayers(s.gamePlayers)) {
            return false;
        }
        for (uint8_t p = 0; p < kMaxPlayers; p++) {
            if (s.mana[p] >= MANA_COUNT || s.life[p] < kMinLife || s.life[p] > kMaxLife
                || s.logCount[p] > kLogSize) {
                return false;
            }
            for (uint8_t q = 0; q < kMaxPlayers; q++) {
                if (s.commander[p][q] > kMaxCommander) {
                    return false;
                }
            }
        }
        return true;
    }

    /** @brief Take a saved state; false, and nothing changes, if it is not valid. */
    bool restore(const GameState &s)
    {
        if (!isValid(s)) {
            return false;
        }
        mState = s;
        clearPending();
        return true;
    }

    /** @brief The state to save. Commit first if the change being keyed in should be in it. */
    const GameState &state() const { return mState; }

    /** @brief A new game on the settings: everyone at the starting total, logs and damage cleared. */
    void newGame()
    {
        mState.gameLife    = mState.startLife;
        mState.gamePlayers = mState.players;
        for (uint8_t p = 0; p < kMaxPlayers; p++) {
            mState.life[p]     = mState.startLife;
            mState.logCount[p] = 0;
            for (uint8_t q = 0; q < kMaxPlayers; q++) {
                mState.commander[p][q] = 0;
            }
        }
        clearPending();
    }

    /** @brief Change a player's total at once; the change is committed later. */
    void adjust(uint8_t player, int16_t delta)
    {
        if (player >= players() || delta == 0) {
            return;
        }
        int32_t life = static_cast<int32_t>(mState.life[player]) + delta;
        if (life > kMaxLife) {
            life = kMaxLife;
        }
        if (life < kMinLife) {
            life = kMinLife;
        }
        // What was actually applied, so the pending sum always matches the
        // distance the total moved, clamped or not.
        mPending[player] += static_cast<int16_t>(life - mState.life[player]);
        mState.life[player] = static_cast<int16_t>(life);
        mIdle[player]       = 0;
        mActive[player]     = true;
    }

    /**
     * @brief One GUI tick: commits any change left alone for kCommitTicks.
     * @return true if a log changed.
     */
    bool tick()
    {
        bool changed = false;
        for (uint8_t p = 0; p < kMaxPlayers; p++) {
            if (mActive[p] && ++mIdle[p] >= kCommitTicks) {
                changed |= commit(p);
            }
        }
        return changed;
    }

    /** @brief Commit every change being keyed in now. @return true if a log changed. */
    bool commitAll()
    {
        bool changed = false;
        for (uint8_t p = 0; p < kMaxPlayers; p++) {
            changed |= commit(p);
        }
        return changed;
    }

    /** @brief True while a player's run of presses has not been committed. */
    bool isActive(uint8_t player) const { return player < kMaxPlayers && mActive[player]; }

    /** @brief The sum of the run of presses not yet committed. */
    int16_t pending(uint8_t player) const { return player < kMaxPlayers ? mPending[player] : 0; }

    int16_t life(uint8_t player) const { return player < kMaxPlayers ? mState.life[player] : 0; }

    uint8_t mana(uint8_t player) const { return player < kMaxPlayers ? mState.mana[player] : 0; }

    /** @brief Players in this game. */
    uint8_t players() const { return mState.gamePlayers; }

    /** @brief The starting total the next new game takes. */
    uint8_t startLife() const { return mState.startLife; }

    /** @brief The players the next new game takes. */
    uint8_t nextPlayers() const { return mState.players; }

    /** @brief What this game started at. */
    uint8_t gameLife() const { return mState.gameLife; }

    /** @brief True if this game counts commander damage: it started at kCommanderLife. */
    bool hasCommander() const { return mState.gameLife == kCommanderLife; }

    uint8_t logCount(uint8_t player) const { return player < kMaxPlayers ? mState.logCount[player] : 0; }

    /** @brief True if no player in the game has a change logged. */
    bool logsEmpty() const
    {
        for (uint8_t p = 0; p < players(); p++) {
            if (mState.logCount[p] != 0) {
                return false;
            }
        }
        return true;
    }

    /** @brief True while any player's run of presses has not been committed. */
    bool anyActive() const
    {
        for (uint8_t p = 0; p < kMaxPlayers; p++) {
            if (mActive[p]) {
                return true;
            }
        }
        return false;
    }

    /** @brief The player's log entry @p i, 0 being the newest. */
    const LogEntry &logEntry(uint8_t player, uint8_t i) const
    {
        return mState.log[player < kMaxPlayers ? player : 0][i < kLogSize ? i : 0];
    }

    /** @brief Commander damage @p player has taken from @p source's commander. */
    uint8_t commander(uint8_t player, uint8_t source) const
    {
        return player < kMaxPlayers && source < kMaxPlayers ? mState.commander[player][source] : 0;
    }

    /** @brief The most commander damage @p player has taken from any one commander. */
    uint8_t mostCommander(uint8_t player) const
    {
        uint8_t most = 0;
        for (uint8_t q = 0; q < players(); q++) {
            if (q != player && commander(player, q) > most) {
                most = commander(player, q);
            }
        }
        return most;
    }

    /**
     * @brief Commander damage to @p player from @p source's commander. The
     *        total moves the other way by as much, as part of the player's
     *        run of presses. Never below 0 or above kMaxCommander.
     * @return The damage actually added (negative if taken off).
     */
    int16_t adjustCommander(uint8_t player, uint8_t source, int16_t delta)
    {
        if (player >= players() || source >= players() || player == source || delta == 0) {
            return 0;
        }
        int32_t v = static_cast<int32_t>(mState.commander[player][source]) + delta;
        if (v < 0) {
            v = 0;
        }
        if (v > kMaxCommander) {
            v = kMaxCommander;
        }
        int16_t applied = static_cast<int16_t>(v - mState.commander[player][source]);
        mState.commander[player][source] = static_cast<uint8_t>(v);
        adjust(player, static_cast<int16_t>(-applied));
        return applied;
    }

    /** @brief The player's next colour (or, with @p step -1, the one before), round the five. */
    void cycleMana(uint8_t player, int8_t step = 1)
    {
        if (player < kMaxPlayers) {
            int m = (mState.mana[player] + step % MANA_COUNT + MANA_COUNT) % MANA_COUNT;
            mState.mana[player] = static_cast<uint8_t>(m);
        }
    }

    /** @brief The next starting total, round kStartLives. Takes effect at the next new game. */
    void cycleStartLife()
    {
        uint8_t i = 0;
        while (i < kStartLifeCount && kStartLives[i] != mState.startLife) {
            i++;
        }
        mState.startLife = kStartLives[(i + 1) % kStartLifeCount];
    }

    /** @brief Two, three, four players, round again. Takes effect at the next new game. */
    void cyclePlayers()
    {
        mState.players = mState.players >= kMaxPlayers ? kMinPlayers : mState.players + 1;
    }

private:
    GameState mState {};
    int16_t   mPending[kMaxPlayers] {};
    uint16_t  mIdle[kMaxPlayers] {};
    bool      mActive[kMaxPlayers] {};

    static bool isPlayers(uint8_t v) { return v >= kMinPlayers && v <= kMaxPlayers; }

    static bool isStartLife(uint8_t v)
    {
        for (uint8_t i = 0; i < kStartLifeCount; i++) {
            if (kStartLives[i] == v) {
                return true;
            }
        }
        return false;
    }

    void clearPending()
    {
        for (uint8_t p = 0; p < kMaxPlayers; p++) {
            mPending[p] = 0;
            mIdle[p]    = 0;
            mActive[p]  = false;
        }
    }

    bool commit(uint8_t p)
    {
        if (!mActive[p]) {
            return false;
        }
        int16_t delta = mPending[p];
        mActive[p]  = false;
        mPending[p] = 0;
        mIdle[p]    = 0;

        // +1 then -1 comes to nothing, and nothing is not worth a line.
        if (delta == 0) {
            return false;
        }

        LogEntry *log = mState.log[p];
        uint8_t   n   = mState.logCount[p] < kLogSize ? mState.logCount[p] + 1 : kLogSize;
        for (uint8_t i = n - 1; i > 0; i--) {
            log[i] = log[i - 1];
        }
        log[0]             = LogEntry{ delta, mState.life[p] };
        mState.logCount[p] = n;
        return true;
    }
};

} // namespace ManaLife

#endif // GAME_HPP

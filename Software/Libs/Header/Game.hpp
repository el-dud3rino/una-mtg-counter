/**
 ******************************************************************************
 * @file    Game.hpp
 * @brief   A two-player life count: the totals, the change still being keyed
 *          in, and a short log of the changes that are done.
 ******************************************************************************
 *
 * Header-only and free of the GUI and the kernel, so the GUI, the service and
 * the unit tests all use the same code.
 *
 * A run of presses on one player's buttons is one change: the total moves at
 * once, and the run's sum is shown beside it until that player's buttons have
 * been left alone for kCommitTicks. Then the change is committed: it goes to
 * the top of that player's log, with the total it left.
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

constexpr uint8_t kPlayers     = 2;
constexpr uint8_t kLogSize     = 6;     ///< Changes kept per player; the screen shows the newest few
constexpr int16_t kMaxLife     = 999;   ///< Three digits fit each half of the screen
constexpr int16_t kMinLife     = -99;
constexpr uint8_t kVersion     = 2;     ///< Bumped whenever GameState's layout changes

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
    uint8_t  startLife;             ///< One of kStartLives
    uint8_t  mana[kPlayers];        ///< Mana, per player
    int16_t  life[kPlayers];
    uint8_t  logCount[kPlayers];    ///< Entries in use per player, newest first
    LogEntry log[kPlayers][kLogSize];
};

class Game {
public:
    /** Ticks without a press before a player's change is committed (10 ticks a second). */
    static constexpr uint16_t kCommitTicks = 25;

    Game()
    {
        mState.version   = kVersion;
        mState.startLife = kStartLives[0];
        mState.mana[0]   = RED;
        mState.mana[1]   = BLUE;
        newGame();
    }

    /** @brief True if @p s looks like a state this build wrote: right version, values in range. */
    static bool isValid(const GameState &s)
    {
        if (s.version != kVersion || !isStartLife(s.startLife)) {
            return false;
        }
        for (uint8_t p = 0; p < kPlayers; p++) {
            if (s.mana[p] >= MANA_COUNT || s.life[p] < kMinLife || s.life[p] > kMaxLife
                || s.logCount[p] > kLogSize) {
                return false;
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

    /** @brief Both players back to the starting total, with empty logs. */
    void newGame()
    {
        for (uint8_t p = 0; p < kPlayers; p++) {
            mState.life[p]     = mState.startLife;
            mState.logCount[p] = 0;
        }
        clearPending();
    }

    /** @brief Change a player's total at once; the change is committed later. */
    void adjust(uint8_t player, int16_t delta)
    {
        if (player >= kPlayers || delta == 0) {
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
        for (uint8_t p = 0; p < kPlayers; p++) {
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
        for (uint8_t p = 0; p < kPlayers; p++) {
            changed |= commit(p);
        }
        return changed;
    }

    /** @brief True while a player's run of presses has not been committed. */
    bool isActive(uint8_t player) const { return player < kPlayers && mActive[player]; }

    /** @brief The sum of the run of presses not yet committed. */
    int16_t pending(uint8_t player) const { return player < kPlayers ? mPending[player] : 0; }

    int16_t life(uint8_t player) const { return player < kPlayers ? mState.life[player] : 0; }

    uint8_t mana(uint8_t player) const { return player < kPlayers ? mState.mana[player] : 0; }

    uint8_t startLife() const { return mState.startLife; }

    uint8_t logCount(uint8_t player) const { return player < kPlayers ? mState.logCount[player] : 0; }

    /** @brief True if neither player has a change logged. */
    bool logsEmpty() const { return mState.logCount[0] == 0 && mState.logCount[1] == 0; }

    /** @brief The player's log entry @p i, 0 being the newest. */
    const LogEntry &logEntry(uint8_t player, uint8_t i) const
    {
        return mState.log[player < kPlayers ? player : 0][i < kLogSize ? i : 0];
    }

    /** @brief The player's next colour (or, with @p step -1, the one before), round the five. */
    void cycleMana(uint8_t player, int8_t step = 1)
    {
        if (player < kPlayers) {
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

private:
    GameState mState {};
    int16_t   mPending[kPlayers] {};
    uint16_t  mIdle[kPlayers] {};
    bool      mActive[kPlayers] {};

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
        for (uint8_t p = 0; p < kPlayers; p++) {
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

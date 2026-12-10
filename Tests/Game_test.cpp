#include "Game.hpp"
#include "GameStore.hpp"

#include "KernelTestDoubles.hpp"

#include <gtest/gtest.h>

using namespace ManaLife;
using SDK::TestSupport::KernelFixture;

namespace {

void idle(Game &g, uint16_t ticks)
{
    for (uint16_t i = 0; i < ticks; i++) {
        g.tick();
    }
}

} // namespace

TEST(Game, StartsAtTwentyWithAnEmptyLog)
{
    Game g;
    EXPECT_EQ(g.life(0), 20);
    EXPECT_EQ(g.life(1), 20);
    EXPECT_TRUE(g.logsEmpty());
    EXPECT_FALSE(g.isActive(0));
    EXPECT_TRUE(Game::isValid(g.state()));
}

TEST(Game, ARunOfPressesIsOneChange)
{
    Game g;
    g.adjust(0, -1);
    g.adjust(0, -1);
    g.adjust(0, -1);
    EXPECT_EQ(g.life(0), 17);
    EXPECT_TRUE(g.isActive(0));
    EXPECT_EQ(g.pending(0), -3);
    EXPECT_EQ(g.logCount(0), 0);

    idle(g, Game::kCommitTicks - 1);
    EXPECT_TRUE(g.isActive(0));

    EXPECT_TRUE(g.tick());
    EXPECT_FALSE(g.isActive(0));
    EXPECT_EQ(g.pending(0), 0);
    ASSERT_EQ(g.logCount(0), 1);
    EXPECT_EQ(g.logCount(1), 0);
    EXPECT_EQ(g.logEntry(0, 0).delta, -3);
    EXPECT_EQ(g.logEntry(0, 0).after, 17);
}

TEST(Game, APressRestartsTheWait)
{
    Game g;
    g.adjust(1, 5);
    idle(g, Game::kCommitTicks - 1);
    g.adjust(1, 1);
    idle(g, Game::kCommitTicks - 1);
    EXPECT_TRUE(g.isActive(1));
    g.tick();
    ASSERT_EQ(g.logCount(1), 1);
    EXPECT_EQ(g.logEntry(1, 0).delta, 6);
    EXPECT_EQ(g.logEntry(1, 0).after, 26);
}

TEST(Game, EachPlayerHasTheirOwnLogNewestFirst)
{
    Game g;
    g.adjust(0, -2);
    idle(g, 10);
    g.adjust(1, -4);
    idle(g, Game::kCommitTicks);
    g.adjust(0, -1);
    g.commitAll();
    ASSERT_EQ(g.logCount(0), 2);
    ASSERT_EQ(g.logCount(1), 1);
    EXPECT_EQ(g.logEntry(0, 0).delta, -1);
    EXPECT_EQ(g.logEntry(0, 1).delta, -2);
    EXPECT_EQ(g.logEntry(1, 0).delta, -4);
}

TEST(Game, OnePlayersRunDoesNotPushTheOthersOut)
{
    Game g;
    g.adjust(1, 3);
    g.commitAll();
    for (int i = 0; i < 20; i++) {
        g.adjust(0, -1);
        g.commitAll();
    }
    ASSERT_EQ(g.logCount(1), 1);
    EXPECT_EQ(g.logEntry(1, 0).after, 23);
}

TEST(Game, AChangeThatCancelsOutIsNotLogged)
{
    Game g;
    g.adjust(0, 1);
    g.adjust(0, -1);
    EXPECT_FALSE(g.commitAll());
    EXPECT_TRUE(g.logsEmpty());
    EXPECT_FALSE(g.isActive(0));
    EXPECT_EQ(g.life(0), 20);
}

TEST(Game, TheLogKeepsTheNewestEntries)
{
    Game g;
    for (int i = 1; i <= kLogSize + 3; i++) {
        g.adjust(0, -1);
        g.commitAll();
    }
    ASSERT_EQ(g.logCount(0), kLogSize);
    EXPECT_EQ(g.logEntry(0, 0).after, 20 - (kLogSize + 3));
    EXPECT_EQ(g.logEntry(0, kLogSize - 1).after, 20 - 4);
}

TEST(Game, TotalsStopAtTheLimitsAndTheChangeMatchesTheMove)
{
    Game g;
    g.adjust(0, 2000);
    EXPECT_EQ(g.life(0), kMaxLife);
    EXPECT_EQ(g.pending(0), kMaxLife - 20);
    g.commitAll();

    g.adjust(1, -500);
    EXPECT_EQ(g.life(1), kMinLife);
    EXPECT_EQ(g.pending(1), kMinLife - 20);
}

TEST(Game, NewGameUsesTheChosenStartingLife)
{
    Game g;
    g.adjust(0, -7);
    g.commitAll();
    g.cycleStartLife();
    EXPECT_EQ(g.startLife(), 30);
    EXPECT_EQ(g.life(0), 13);    // no reset until a new game
    g.cycleStartLife();
    EXPECT_EQ(g.startLife(), 40);
    g.newGame();
    EXPECT_EQ(g.life(0), 40);
    EXPECT_EQ(g.life(1), 40);
    EXPECT_TRUE(g.logsEmpty());
    g.cycleStartLife();
    EXPECT_EQ(g.startLife(), 20);
}

TEST(Game, ManaCyclesRoundTheFive)
{
    Game g;
    uint8_t first = g.mana(1);
    for (int i = 0; i < MANA_COUNT; i++) {
        g.cycleMana(1);
        EXPECT_LT(g.mana(1), MANA_COUNT);
    }
    EXPECT_EQ(g.mana(1), first);
    g.cycleMana(1, -1);
    EXPECT_EQ(g.mana(1), (first + MANA_COUNT - 1) % MANA_COUNT);
    g.cycleMana(1, 1);
    EXPECT_EQ(g.mana(1), first);
}

TEST(Game, RestoreRefusesABadState)
{
    Game      g;
    GameState s = g.state();
    s.mana[0]   = MANA_COUNT;
    EXPECT_FALSE(g.restore(s));

    s           = g.state();
    s.startLife = 25;
    EXPECT_FALSE(g.restore(s));

    s          = g.state();
    s.version  = kVersion + 1;
    EXPECT_FALSE(g.restore(s));

    s          = g.state();
    s.life[1]  = 7;
    EXPECT_TRUE(g.restore(s));
    EXPECT_EQ(g.life(1), 7);
}

TEST(GameStore, SavesAndLoadsTheGame)
{
    KernelFixture fx;
    GameStore     store(fx.kernel.fs);

    Game g;
    g.cycleMana(0);
    g.adjust(1, -6);
    g.commitAll();
    ASSERT_TRUE(store.save(g.state()));
    ASSERT_TRUE(store.save(g.state()));     // and again, over the first

    GameState loaded {};
    ASSERT_TRUE(store.load(loaded));
    Game h;
    ASSERT_TRUE(h.restore(loaded));
    EXPECT_EQ(h.life(1), 14);
    EXPECT_EQ(h.mana(0), g.mana(0));
    ASSERT_EQ(h.logCount(1), 1);
    EXPECT_EQ(h.logEntry(1, 0).delta, -6);
    EXPECT_FALSE(fx.fileSystem.exist(GameStore::kNewFile));
}

TEST(GameStore, NothingSavedIsNoGame)
{
    KernelFixture fx;
    GameStore     store(fx.kernel.fs);
    GameState     s {};
    EXPECT_FALSE(store.load(s));
}

TEST(GameStore, FindsTheGameWhenTheMoveWasCutShort)
{
    KernelFixture fx;
    GameStore     store(fx.kernel.fs);
    Game          g;
    g.adjust(0, 3);
    g.commitAll();
    ASSERT_TRUE(store.save(g.state()));
    ASSERT_TRUE(fx.fileSystem.rename(GameStore::kFile, GameStore::kNewFile));

    GameState s {};
    ASSERT_TRUE(store.load(s));
    EXPECT_EQ(s.life[0], 23);
}

TEST(GameStore, AShortFileIsNoGame)
{
    KernelFixture fx;
    {
        auto f = fx.kernel.fs.file(GameStore::kFile);
        ASSERT_TRUE(f->open(true, true));
        size_t put = 0;
        f->write("abc", 3, put);
        f->close();
    }
    GameStore store(fx.kernel.fs);
    GameState s {};
    EXPECT_FALSE(store.load(s));
}

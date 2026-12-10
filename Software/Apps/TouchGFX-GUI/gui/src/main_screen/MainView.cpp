#include <gui/main_screen/MainView.hpp>
#include <gui/common/ManaPalette.hpp>

#include "SDK/GUI/Button.hpp"

using namespace ManaLife;
namespace Btn = SDK::GUI::Button;

namespace {

/// Per button, in MainView's order: its codes, whose total it moves and which way.
struct ButtonMap {
    uint8_t click, press, release;
    uint8_t player;
    int8_t  sign;
};

constexpr ButtonMap kButtons[] = {
    { Btn::L1, Btn::L1_PRESS, Btn::L1_RELEASE, 0, +1 },
    { Btn::L2, Btn::L2_PRESS, Btn::L2_RELEASE, 0, -1 },
    { Btn::R1, Btn::R1_PRESS, Btn::R1_RELEASE, 1, +1 },
    { Btn::R2, Btn::R2_PRESS, Btn::R2_RELEASE, 1, -1 },
};

enum MenuRow : uint8_t { ROW_NEW_GAME, ROW_START, ROW_LEFT, ROW_RIGHT, ROW_EXIT };

} // namespace

MainView::MainView()
{
}

void MainView::setupScreen()
{
    MainViewBase::setupScreen();
    showGame();
    openPicker();
}

void MainView::tearDownScreen()
{
    MainViewBase::tearDownScreen();
}


// Buttons

void MainView::handleKeyEvent(uint8_t key)
{
    // The kernel's own chord code. It comes after both presses, so the chord
    // has usually fired already, from them.
    if (key == Btn::L1R2) {
        chord();
        return;
    }

    for (uint8_t i = 0; i < kButtonCount; i++) {
        const ButtonMap &b = kButtons[i];
        Hold &h = mHold[i];

        if (key == b.press) {
            h = Hold{};
            h.down = true;
            h.seen = true;
            // The game counts presses, not clicks: the kernel holds clicks
            // back whenever two buttons are down at once, and two players
            // often press together. The picker does too, for the same reason.
            if (mPicking) {
                pickKey(i);
            } else if (!mMenuOpen) {
                presenter->adjust(b.player, b.sign);
                h.counted = true;
            }
            // Top left and bottom right down together, in either order. Seen
            // here from the presses rather than waiting for the kernel's chord
            // code, which the simulator cannot send.
            if (mHold[kL1].down && mHold[kR2].down) {
                chord();
            }
            return;
        }

        if (key == b.release) {
            h.down = false;
            bool anyDown = false;
            for (const auto &o : mHold) {
                anyDown |= o.down;
            }
            if (!anyDown) {
                mChordFired = false;
            }
            return;
        }

        if (key == b.click) {
            if (h.cancelled) {
                return;
            }
            if (mMenuOpen) {
                menuKey(key);
            } else if (!h.seen) {
                // A click with no press before it. On the watch the press
                // always comes first and has acted already; this is the
                // simulator's keyboard, whose 1-4 keys send only the click.
                if (mPicking) {
                    pickKey(i);
                } else {
                    presenter->adjust(b.player, b.sign);
                }
            }
            return;
        }
    }
}

void MainView::chord()
{
    if (mChordFired) {
        return;
    }
    mChordFired = true;

    // The buttons in the chord count for nothing: take back the steps their
    // presses made. The change comes to nothing, and is not logged.
    for (uint8_t i = 0; i < kButtonCount; i++) {
        Hold &h = mHold[i];
        if (!h.down) {
            continue;
        }
        if (h.counted && !mMenuOpen) {
            presenter->adjust(kButtons[i].player, -kButtons[i].sign * h.steps());
        }
        if (h.picked != 0) {
            presenter->cycleMana(kButtons[i].player, -h.picked);
        }
        h.cancelled = true;
    }

    if (mPicking) {
        closePicker();
    } else if (mMenuOpen) {
        closeMenu();
    } else {
        openMenu();
    }
}

void MainView::handleTickEvent()
{
    if (mMenuOpen || mPicking) {
        return;
    }

    for (uint8_t i = 0; i < kButtonCount; i++) {
        Hold &h = mHold[i];
        if (!h.down || h.cancelled || !h.counted) {
            continue;
        }
        h.ticks++;
        // Held, the total goes on in fives: the first step makes the press's
        // 1 up to 5, then one every kHoldRepeat ticks.
        if (h.ticks >= kHoldStart && (h.ticks - kHoldStart) % kHoldRepeat == 0) {
            int16_t step = h.holdSteps == 0 ? kHoldStep - 1 : kHoldStep;
            h.holdSteps++;
            presenter->adjust(kButtons[i].player, kButtons[i].sign * step);
        }
    }
}


// The game

void MainView::showGame()
{
    showSide(0);
    showSide(1);
    showLog();
    if (mMenuOpen) {
        showMenu();
    }
    if (mPicking) {
        showPicker();
    }
}


// The colour picker

void MainView::pickKey(uint8_t button)
{
    // Top steps back through the colours, bottom steps on: the arrows by the
    // buttons point the way.
    const ButtonMap &b = kButtons[button];
    int8_t step = static_cast<int8_t>(-b.sign);
    presenter->cycleMana(b.player, step);
    mHold[button].picked = step;
    showPicker();
}

void MainView::openPicker()
{
    mPicking = true;
    picker.setVisible(true);
    showPicker();
}

void MainView::closePicker()
{
    mPicking = false;
    picker.setVisible(false);
    picker.invalidate();
    showGame();
}

void MainView::showPicker()
{
    const Game &game = presenter->game();
    touchgfx::Box                     *bg[kPlayers]   = { &pickLeftBg, &pickRightBg };
    touchgfx::Image                   *pip[kPlayers]  = { &pickPipLeft, &pickPipRight };
    touchgfx::TextAreaWithOneWildcard *name[kPlayers] = { &pickNameLeft, &pickNameRight };
    touchgfx::Unicode::UnicodeChar    *buf[kPlayers]  = { pickNameLeftBuffer, pickNameRightBuffer };

    for (uint8_t p = 0; p < kPlayers; p++) {
        const ManaLook &l = look(game.mana(p));
        bg[p]->setColor(l.bg);
        pip[p]->setBitmap(touchgfx::Bitmap(l.pipLarge));
        touchgfx::Unicode::strncpy(buf[p], l.name, PICKNAMELEFT_SIZE);
        name[p]->setColor(l.life);
    }
    picker.invalidate();
}

void MainView::showSide(uint8_t player)
{
    const Game     &game = presenter->game();
    const ManaLook &l    = look(game.mana(player));

    touchgfx::Box                     &bg    = player == 0 ? leftBg : rightBg;
    touchgfx::Image                   &pip   = player == 0 ? pipLeft : pipRight;
    touchgfx::TextAreaWithOneWildcard &life  = player == 0 ? lifeLeft : lifeRight;
    touchgfx::TextAreaWithOneWildcard &delta = player == 0 ? deltaLeft : deltaRight;
    touchgfx::Unicode::UnicodeChar    *lifeBuf  = player == 0 ? lifeLeftBuffer : lifeRightBuffer;
    touchgfx::Unicode::UnicodeChar    *deltaBuf = player == 0 ? deltaLeftBuffer : deltaRightBuffer;

    bg.setColor(l.bg);
    bg.invalidate();
    pip.setBitmap(touchgfx::Bitmap(l.pip));
    pip.invalidate();

    touchgfx::Unicode::snprintf(lifeBuf, LIFELEFT_SIZE, "%d", game.life(player));
    life.setColor(l.life);
    life.invalidate();

    bool active = game.isActive(player) && game.pending(player) != 0;
    if (active) {
        touchgfx::Unicode::snprintf(deltaBuf, DELTALEFT_SIZE, "%+d", game.pending(player));
        delta.setColor(l.accent);
    }
    delta.setVisible(active);
    delta.invalidate();
}

touchgfx::TextAreaWithOneWildcard *MainView::logText(uint8_t row, uint8_t player)
{
    touchgfx::TextAreaWithOneWildcard *left[kLogRows]  = { &logLeft0, &logLeft1, &logLeft2 };
    touchgfx::TextAreaWithOneWildcard *right[kLogRows] = { &logRight0, &logRight1, &logRight2 };
    return player == 0 ? left[row] : right[row];
}

void MainView::showLog()
{
    const Game &game = presenter->game();
    touchgfx::Unicode::UnicodeChar *leftBuf[kLogRows]  = { logLeft0Buffer, logLeft1Buffer, logLeft2Buffer };
    touchgfx::Unicode::UnicodeChar *rightBuf[kLogRows] = { logRight0Buffer, logRight1Buffer, logRight2Buffer };

    // Each side shows its own newest changes, under its own total. The totals
    // sit by the centre line and the changes outside, so the columns mirror.
    for (uint8_t p = 0; p < kPlayers; p++) {
        const ManaLook &l = look(game.mana(p));
        for (uint8_t row = 0; row < kLogRows; row++) {
            touchgfx::TextAreaWithOneWildcard *t = logText(row, p);
            bool shown = row < game.logCount(p);
            if (shown) {
                const LogEntry &e = game.logEntry(p, row);
                if (p == 0) {
                    touchgfx::Unicode::snprintf(leftBuf[row], LOGLEFT0_SIZE, "%+d  %d", e.delta, e.after);
                } else {
                    touchgfx::Unicode::snprintf(rightBuf[row], LOGRIGHT0_SIZE, "%d  %+d", e.after, e.delta);
                }
                t->setColor(row == 0 ? l.life : l.dim);
            }
            t->setVisible(shown);
            t->invalidate();
        }
    }

    // Until something is logged, the log's place tells how to reach the menu.
    // The line between the halves would cut through it.
    bool showHint = game.logsEmpty() && !game.isActive(0) && !game.isActive(1);
    hint.setVisible(showHint);
    hint.invalidate();
    divider.setVisible(!showHint);
    divider.invalidate();
}


// The menu

void MainView::openMenu()
{
    presenter->save();
    mMenuOpen   = true;
    mMenuCursor = ROW_NEW_GAME;
    menu.setVisible(true);
    showMenu();
    menu.invalidate();
}

void MainView::closeMenu()
{
    mMenuOpen = false;
    menu.setVisible(false);
    menu.invalidate();
    showGame();
}

void MainView::menuKey(uint8_t key)
{
    switch (key) {
        case Btn::L1:
            mMenuCursor = (mMenuCursor + kMenuRows - 1) % kMenuRows;
            showMenu();
            break;
        case Btn::L2:
            mMenuCursor = (mMenuCursor + 1) % kMenuRows;
            showMenu();
            break;
        case Btn::R1:
            chooseMenuRow();
            break;
        case Btn::R2:
            closeMenu();
            break;
        default:
            break;
    }
}

void MainView::chooseMenuRow()
{
    switch (mMenuCursor) {
        case ROW_NEW_GAME:
            presenter->newGame();
            closeMenu();
            openPicker();
            break;
        case ROW_START:
            presenter->cycleStartLife();
            showMenu();
            break;
        case ROW_LEFT:
        case ROW_RIGHT:
            presenter->cycleMana(mMenuCursor == ROW_LEFT ? 0 : 1);
            showMenu();
            break;
        case ROW_EXIT:
            presenter->exit();
            break;
        default:
            break;
    }
}

void MainView::showMenu()
{
    const Game &game = presenter->game();

    touchgfx::Unicode::snprintf(menuRow1Buffer, MENUROW1_SIZE, "%d", game.startLife());
    touchgfx::Unicode::strncpy(menuRow2Buffer, look(game.mana(0)).name, MENUROW2_SIZE);
    touchgfx::Unicode::strncpy(menuRow3Buffer, look(game.mana(1)).name, MENUROW3_SIZE);

    // The players' rows are written in their colours.
    menuRow2.setColor(look(game.mana(0)).life);
    menuRow3.setColor(look(game.mana(1)).life);

    menuCursor.setY(menuRow0.getY() - 2 + mMenuCursor * (menuRow1.getY() - menuRow0.getY()));
    menu.invalidate();
}

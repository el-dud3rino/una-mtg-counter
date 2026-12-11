#include <gui/main_screen/MainView.hpp>
#include <gui/common/ManaPalette.hpp>

#include <texts/TextKeysAndLanguages.hpp>

#include "SDK/GUI/Button.hpp"

using namespace ManaLife;
namespace Btn = SDK::GUI::Button;
using touchgfx::Color;
typedef touchgfx::Unicode::UnicodeChar UnicodeChar;

namespace {

/// Per button, in MainView's order: its codes, and, with two players, whose
/// total it moves and which way. At a table the left buttons move the chosen
/// seat's total the same way, and the right ones choose the seat.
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

/// The commander damage screen's rows: where the first starts, and the step.
constexpr int16_t kCmdrTop  = 84;
constexpr int16_t kCmdrStep = 43;

bool isLeft(uint8_t button) { return kButtons[button].player == 0; }

enum MenuRow : uint8_t { ROW_COMMANDER, ROW_NEW_GAME, ROW_PLAYERS, ROW_START, ROW_COLOURS, ROW_EXIT };

const touchgfx::colortype kGrey    = Color::getColorFromRGB(0xAA, 0xAA, 0xAA);
const touchgfx::colortype kDark    = Color::getColorFromRGB(0x55, 0x55, 0x55);
const touchgfx::colortype kWhite   = Color::getColorFromRGB(0xFF, 0xFF, 0xFF);

void setText(touchgfx::TextArea &t, TypedTextId id, int16_t x, int16_t y, int16_t w, int16_t h,
             touchgfx::colortype colour)
{
    t.setTypedText(touchgfx::TypedText(id));
    t.setPosition(x, y, w, h);
    t.setColor(colour);
}

void setText(touchgfx::TextAreaWithOneWildcard &t, TypedTextId id, UnicodeChar *buf,
             int16_t x, int16_t y, int16_t w, int16_t h)
{
    t.setTypedText(touchgfx::TypedText(id));
    buf[0] = 0;
    t.setWildcard(buf);
    t.setPosition(x, y, w, h);
}

} // namespace

MainView::MainView()
{
}

void MainView::setupScreen()
{
    MainViewBase::setupScreen();

    // Over the two-player screen, under the picker and the menu.
    buildTable();
    buildCommander();
    setText(markLeft, T_TMP_SEAT_LINE, markLeftBuf, 82, 40, 36, 18);
    setText(markRight, T_TMP_SEAT_LINE, markRightBuf, 122, 40, 36, 18);
    insert(&hint, markLeft);
    insert(&markLeft, markRight);
    insert(&markRight, table);
    insert(&table, cmdr);

    showGame();
    openPicker();
}

void MainView::tearDownScreen()
{
    MainViewBase::tearDownScreen();
}

bool MainView::isTable() const
{
    return presenter->game().players() > 2;
}


// Buttons

void MainView::handleKeyEvent(uint8_t key)
{
    // The kernel's own chord code. It comes after both presses, so the chord
    // has usually fired already, from them.
    if (key == Btn::L1R2) {
        bool anyDown = false;
        for (const auto &o : mHold) {
            anyDown |= o.down;
        }
        chord();
        // With no button down there will be no release to clear the latch:
        // the simulator's z key sends only this code. Clear it now, or the
        // next z is ignored.
        if (!anyDown) {
            mChordFired = false;
        }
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
            if (!mMenuOpen && !mCmdrOpen) {
                pressAction(i);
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
            } else if (mCmdrOpen) {
                // One person works this screen, so clicks will do.
                cmdrKey(i);
            } else if (isTable() && !isLeft(i)) {
                // Choosing the seat. One person does it, so the click will do.
                selectSeat(kButtons[i].sign);
            } else if (!h.seen) {
                // A click with no press before it. On the watch the press
                // always comes first and has acted already; this is the
                // simulator's keyboard, whose 1-4 keys send only the click.
                pressAction(i);
            }
            return;
        }
    }
}

void MainView::pressAction(uint8_t button)
{
    const ButtonMap &b = kButtons[button];
    Hold &h = mHold[button];

    uint8_t player;
    if (!isTable()) {
        player = b.player;
    } else if (isLeft(button)) {
        player = mSelected;
    } else {
        return;     // the seat buttons act on their click
    }
    h.player = static_cast<int8_t>(player);

    if (mPicking) {
        // Top steps back through the colours, bottom steps on: the arrows by
        // the buttons point the way.
        int8_t step = static_cast<int8_t>(-b.sign);
        presenter->cycleMana(player, step);
        h.picked = step;
        showGame();
    } else {
        presenter->adjust(player, b.sign);
        h.counted = true;
    }
}

void MainView::selectSeat(int8_t step)
{
    uint8_t n = presenter->game().players();
    mSelected = static_cast<uint8_t>((mSelected + n + step) % n);
    showGame();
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
        if (h.counted && h.player >= 0) {
            presenter->adjust(static_cast<uint8_t>(h.player), -kButtons[i].sign * h.steps());
        }
        if (h.picked != 0 && h.player >= 0) {
            presenter->cycleMana(static_cast<uint8_t>(h.player), -h.picked);
        }
        h.cancelled = true;
    }

    if (mPicking) {
        closePicker();
    } else if (mCmdrOpen) {
        closeCommander();
    } else if (mMenuOpen) {
        closeMenu();
    } else {
        openMenu();
    }
}

void MainView::handleTickEvent()
{
    if (mMenuOpen || mCmdrOpen) {
        return;
    }

    if (mPicking) {
        return;
    }

    for (uint8_t i = 0; i < kButtonCount; i++) {
        Hold &h = mHold[i];
        if (!h.down || h.cancelled || !h.counted || h.player < 0) {
            continue;
        }
        h.ticks++;
        // Held, the total goes on in fives: the first step makes the press's
        // 1 up to 5, then one every kHoldRepeat ticks.
        if (h.ticks >= kHoldStart && (h.ticks - kHoldStart) % kHoldRepeat == 0) {
            int16_t step = h.holdSteps == 0 ? kHoldStep - 1 : kHoldStep;
            h.holdSteps++;
            presenter->adjust(static_cast<uint8_t>(h.player), kButtons[i].sign * step);
        }
    }
}


// The game

void MainView::showGame()
{
    const Game &game = presenter->game();
    if (mSelected >= game.players()) {
        mSelected = 0;
    }

    bool tableShown = isTable();
    if (tableShown) {
        layoutTable(game.players());
        for (uint8_t s = 0; s < game.players(); s++) {
            showSeat(s);
        }
    } else {
        showSide(0);
        showSide(1);
        showLog();
        showMark(markLeft, markLeftBuf, sizeof(markLeftBuf) / sizeof(markLeftBuf[0]), 0);
        showMark(markRight, markRightBuf, sizeof(markRightBuf) / sizeof(markRightBuf[0]), 1);
    }
    table.setVisible(tableShown);
    table.invalidate();

    if (mMenuOpen) {
        showMenu();
    }
    if (mPicking) {
        showPicker();
    }
    if (mCmdrOpen) {
        showCommander();
    }
}

void MainView::showMark(touchgfx::TextAreaWithOneWildcard &mark, UnicodeChar *buf, uint16_t size,
                        uint8_t player)
{
    const Game &game = presenter->game();
    uint8_t most = game.mostCommander(player);
    bool shown = game.hasCommander() && most > 0 && !mPicking;
    if (shown) {
        touchgfx::Unicode::snprintf(buf, size, "C%d", most);
        mark.setColor(most >= kCommanderLethal ? lethalColour() : look(game.mana(player)).life);
    }
    mark.setVisible(shown);
    mark.invalidate();
}


// The colour picker

void MainView::openPicker()
{
    mPicking = true;
    mSelected = 0;
    showGame();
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
    // At a table the seats show their colours in place.
    picker.setVisible(!isTable());
    picker.invalidate();
    if (isTable()) {
        return;
    }

    const Game &game = presenter->game();
    touchgfx::Box                     *bg[2]   = { &pickLeftBg, &pickRightBg };
    touchgfx::Image                   *pip[2]  = { &pickPipLeft, &pickPipRight };
    touchgfx::TextAreaWithOneWildcard *name[2] = { &pickNameLeft, &pickNameRight };
    UnicodeChar                       *buf[2]  = { pickNameLeftBuffer, pickNameRightBuffer };

    for (uint8_t p = 0; p < 2; p++) {
        const ManaLook &l = look(game.mana(p));
        bg[p]->setColor(l.bg);
        pip[p]->setBitmap(touchgfx::Bitmap(l.pipLarge));
        touchgfx::Unicode::strncpy(buf[p], l.name, PICKNAMELEFT_SIZE);
        name[p]->setColor(l.life);
    }
}


// Two players

void MainView::showSide(uint8_t player)
{
    const Game     &game = presenter->game();
    const ManaLook &l    = look(game.mana(player));

    touchgfx::Box                     &bg    = player == 0 ? leftBg : rightBg;
    touchgfx::Image                   &pip   = player == 0 ? pipLeft : pipRight;
    touchgfx::TextAreaWithOneWildcard &life  = player == 0 ? lifeLeft : lifeRight;
    touchgfx::TextAreaWithOneWildcard &delta = player == 0 ? deltaLeft : deltaRight;
    UnicodeChar *lifeBuf  = player == 0 ? lifeLeftBuffer : lifeRightBuffer;
    UnicodeChar *deltaBuf = player == 0 ? deltaLeftBuffer : deltaRightBuffer;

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
    UnicodeChar *leftBuf[kLogRows]  = { logLeft0Buffer, logLeft1Buffer, logLeft2Buffer };
    UnicodeChar *rightBuf[kLogRows] = { logRight0Buffer, logRight1Buffer, logRight2Buffer };

    // Each side shows its own newest changes, under its own total. The totals
    // sit by the centre line and the changes outside, so the columns mirror.
    for (uint8_t p = 0; p < 2; p++) {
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
    bool showHint = game.logsEmpty() && !game.anyActive();
    hint.setVisible(showHint);
    hint.invalidate();
    divider.setVisible(!showHint);
    divider.invalidate();
}


// Three or four players

void MainView::buildTable()
{
    table.setPosition(0, 0, HAL::DISPLAY_WIDTH, HAL::DISPLAY_HEIGHT);
    table.setVisible(false);

    for (Seat &s : mSeats) {
        table.add(s.bg);
    }
    tableLineV.setColor(kDark);
    tableLineH.setColor(kDark);
    table.add(tableLineV);
    table.add(tableLineH);

    for (Seat &s : mSeats) {
        setText(s.delta, T_TMP_SEAT_DELTA, s.deltaBuf, 0, 0, 80, 24);
        setText(s.mark, T_TMP_SEAT_LINE, s.markBuf, 0, 0, 36, 18);
        setText(s.life, T_TMP_SEAT_LIFE, s.lifeBuf, 0, 0, 100, 42);
        setText(s.line, T_TMP_SEAT_LINE, s.lineBuf, 0, 0, 104, 18);
        setText(s.pickName, T_TMP_PICK_NAME, s.nameBuf, 0, 0, 100, 26);
        table.add(s.pip);
        table.add(s.delta);
        table.add(s.mark);
        table.add(s.life);
        table.add(s.bar);
        table.add(s.line);
        table.add(s.pickPip);
        table.add(s.pickName);
    }

    // The left buttons' signs, as on the two-player screen.
    setText(tablePlus, T_TEXT_PLUS, plusLeft.getX(), plusLeft.getY(), plusLeft.getWidth(),
            plusLeft.getHeight(), kGrey);
    setText(tableMinus, T_TEXT_MINUS, minusLeft.getX(), minusLeft.getY(), minusLeft.getWidth(),
            minusLeft.getHeight(), kGrey);
    table.add(tablePlus);
    table.add(tableMinus);
}

void MainView::layoutTable(uint8_t players)
{
    if (mTableFor == players) {
        return;
    }
    mTableFor = players;

    // Seats go round clockwise from the top left. With three, the third has
    // the bottom half to itself.
    tableLineH.setPosition(0, 119, 240, 2);
    tableLineV.setPosition(119, 0, 2, players == 4 ? 240 : 119);

    for (uint8_t i = 0; i < kMaxPlayers; i++) {
        Seat &s = mSeats[i];
        bool top   = i < 2;
        bool right = i == 1 || i == 2;
        bool whole = players == 3 && i == 2;     // the whole bottom half

        int16_t x  = right && !whole ? 121 : 0;
        int16_t y  = top ? 0 : 121;
        int16_t w  = whole ? 240 : 119;
        int16_t cx = whole ? 120 : (right ? 168 : 72);
        s.bg.setPosition(x, y, w, 119);

        // Top seats read down from the pip to the log; bottom seats mirror
        // that, so the wide lines sit by the middle, where the round screen
        // is widest.
        int16_t pipY  = top ? 20 : 198;
        int16_t lifeY = top ? 48 : 146;
        int16_t barY  = top ? 92 : 191;
        int16_t lineY = top ? 99 : 124;

        s.pip.setXY(cx - 12, pipY);
        s.delta.setXY(cx - 40, pipY);
        // The commander mark sits beside the pip, towards the middle.
        s.mark.setXY(right && !whole ? cx - 50 : cx + 14, pipY + 4);
        s.life.setXY(cx - 50, lifeY);
        s.bar.setPosition(cx - 22, barY, 44, 3);
        s.line.setXY(cx - 52, lineY);

        s.pickPip.setXY(cx - 20, top ? 22 : 160);
        s.pickName.setXY(cx - 50, top ? 66 : 126);

        // A seat not in this game shows nothing; showSeat sets the rest.
        bool used = i < players;
        touchgfx::Drawable *parts[] = { &s.bg, &s.pip, &s.delta, &s.mark, &s.life, &s.bar,
                                        &s.line, &s.pickPip, &s.pickName };
        for (touchgfx::Drawable *d : parts) {
            if (!used || d == &s.bg) {
                d->setVisible(used);
            }
        }
    }
    table.invalidate();
}

void MainView::showSeat(uint8_t seat)
{
    const Game     &game = presenter->game();
    const ManaLook &l    = look(game.mana(seat));
    Seat           &s    = mSeats[seat];

    s.bg.setColor(l.bg);
    s.bar.setColor(l.life);
    s.bar.setVisible(seat == mSelected);

    bool topSeat = seat < 2;
    if (mPicking) {
        s.pickPip.setBitmap(touchgfx::Bitmap(l.pip));
        touchgfx::Unicode::strncpy(s.nameBuf, l.name, sizeof(s.nameBuf) / sizeof(s.nameBuf[0]));
        s.pickName.setColor(l.life);
        // Under the name on top, between the name and the pip below.
        s.bar.setY(topSeat ? 94 : 155);
    } else {
        s.bar.setY(topSeat ? 92 : 191);
    }
    s.pickPip.setVisible(mPicking);
    s.pickName.setVisible(mPicking);

    bool playing = !mPicking;
    touchgfx::Unicode::snprintf(s.lifeBuf, sizeof(s.lifeBuf) / sizeof(s.lifeBuf[0]), "%d", game.life(seat));
    s.life.setColor(l.life);
    s.life.setVisible(playing);

    // While a change is keyed in, its sum takes the pip's place.
    bool active = game.isActive(seat) && game.pending(seat) != 0;
    if (active) {
        touchgfx::Unicode::snprintf(s.deltaBuf, sizeof(s.deltaBuf) / sizeof(s.deltaBuf[0]), "%+d",
                                    game.pending(seat));
        s.delta.setColor(l.accent);
    }
    s.pip.setBitmap(touchgfx::Bitmap(l.pipSmall));
    s.pip.setVisible(playing && !active);
    s.delta.setVisible(playing && active);

    // The newest few changes on one line, newest first.
    uint8_t n = game.logCount(seat) < kLogRows ? game.logCount(seat) : kLogRows;
    const uint16_t size = sizeof(s.lineBuf) / sizeof(s.lineBuf[0]);
    if (n == 1) {
        touchgfx::Unicode::snprintf(s.lineBuf, size, "%+d", game.logEntry(seat, 0).delta);
    } else if (n == 2) {
        touchgfx::Unicode::snprintf(s.lineBuf, size, "%+d  %+d", game.logEntry(seat, 0).delta,
                                    game.logEntry(seat, 1).delta);
    } else if (n == 3) {
        touchgfx::Unicode::snprintf(s.lineBuf, size, "%+d  %+d  %+d", game.logEntry(seat, 0).delta,
                                    game.logEntry(seat, 1).delta, game.logEntry(seat, 2).delta);
    }
    s.line.setColor(l.life);
    s.line.setVisible(playing && n > 0);

    showMark(s.mark, s.markBuf, sizeof(s.markBuf) / sizeof(s.markBuf[0]), seat);
}


// Commander damage

void MainView::buildCommander()
{
    cmdr.setPosition(0, 0, HAL::DISPLAY_WIDTH, HAL::DISPLAY_HEIGHT);
    cmdr.setVisible(false);

    cmdrBg.setPosition(0, 0, 240, 240);
    cmdrBg.setColor(Color::getColorFromRGB(0, 0, 0));
    cmdrBand.setPosition(0, 0, 240, 80);
    cmdr.add(cmdrBg);
    cmdr.add(cmdrBand);

    // The player first, then the title under them, so it reads down the
    // screen: this player, damage taken by them, from each commander below.
    cmdrSeat.setXY(84, 16);
    cmdrPip.setXY(116, 8);
    setText(cmdrTitle, T_TEXT_CMDR_TITLE, 40, 54, 160, 18, kGrey);
    cmdr.add(cmdrTitle);
    cmdr.add(cmdrSeat);
    cmdr.add(cmdrPip);

    // An outline, so the seat maps' grey still shows inside it.
    cmdrCursor.setColor(Color::getColorFromRGB(0, 0, 0));
    cmdrCursor.setBorderColor(kGrey);
    cmdrCursor.setBorderSize(2);
    cmdr.add(cmdrCursor);
    for (uint8_t r = 0; r < kCmdrRows; r++) {
        int16_t y = kCmdrTop + kCmdrStep * r;
        cmdrRowSeat[r].setXY(58, y + 9);
        cmdrRowPip[r].setXY(90, y + 1);
        setText(cmdrRowValue[r], T_TMP_CMDR_VALUE, cmdrRowBuf[r], 134, y + 10, 52, 24);
        cmdr.add(cmdrRowSeat[r]);
        cmdr.add(cmdrRowPip[r]);
        cmdr.add(cmdrRowValue[r]);
    }

    // What the buttons do, by the buttons.
    setText(cmdrPlus, T_TEXT_PLUS, plusLeft.getX(), plusLeft.getY(), plusLeft.getWidth(),
            plusLeft.getHeight(), kGrey);
    setText(cmdrMinus, T_TEXT_MINUS, minusLeft.getX(), minusLeft.getY(), minusLeft.getWidth(),
            minusLeft.getHeight(), kGrey);
    cmdrNext.setBitmap(touchgfx::Bitmap(BITMAP_ARROWDOWN_14X9_ID));
    cmdrNext.setXY(pickDownRight.getX(), pickUpRight.getY() + 4);
    setText(cmdrDone, T_TEXT_CMDR_DONE, 186, 166, 36, 18, kGrey);
    cmdr.add(cmdrPlus);
    cmdr.add(cmdrMinus);
    cmdr.add(cmdrNext);
    cmdr.add(cmdrDone);
}

uint8_t MainView::cmdrSource(uint8_t row) const
{
    // The other players, in seat order.
    return row < mCmdrPlayer ? row : row + 1;
}

void MainView::openCommander(uint8_t player)
{
    if (!presenter->game().hasCommander()) {
        return;
    }
    mCmdrOpen   = true;
    mCmdrPlayer = player < presenter->game().players() ? player : 0;
    mCmdrRow    = 0;
    cmdr.setVisible(true);
    showCommander();
}

void MainView::closeCommander()
{
    mCmdrOpen = false;
    cmdr.setVisible(false);
    cmdr.invalidate();
    // Back at the table on the seat last looked at.
    presenter->save();
    if (isTable()) {
        mSelected = mCmdrPlayer;
    }
    showGame();
}

void MainView::cmdrKey(uint8_t button)
{
    const Game &game = presenter->game();
    switch (button) {
        case kL1:
        case kL1 + 1:
            presenter->adjustCommander(mCmdrPlayer, cmdrSource(mCmdrRow), kButtons[button].sign);
            showCommander();
            break;
        case kR1:
            // Down the other players, then on to the next player's damage.
            if (++mCmdrRow >= game.players() - 1) {
                mCmdrRow    = 0;
                mCmdrPlayer = static_cast<uint8_t>((mCmdrPlayer + 1) % game.players());
            }
            showCommander();
            break;
        case kR2:
            closeCommander();
            break;
        default:
            break;
    }
}

void MainView::showCommander()
{
    const Game     &game = presenter->game();
    uint8_t         n    = game.players();
    const ManaLook &l    = look(game.mana(mCmdrPlayer));

    cmdrBand.setColor(l.bg);
    cmdrSeat.setBitmap(touchgfx::Bitmap(seatMap(n, mCmdrPlayer)));
    cmdrPip.setBitmap(touchgfx::Bitmap(l.pip));

    for (uint8_t r = 0; r < kCmdrRows; r++) {
        bool shown = r < n - 1;
        cmdrRowSeat[r].setVisible(shown);
        cmdrRowPip[r].setVisible(shown);
        cmdrRowValue[r].setVisible(shown);
        if (!shown) {
            continue;
        }
        uint8_t src = cmdrSource(r);
        uint8_t dmg = game.commander(mCmdrPlayer, src);
        cmdrRowSeat[r].setBitmap(touchgfx::Bitmap(seatMap(n, src)));
        cmdrRowPip[r].setBitmap(touchgfx::Bitmap(look(game.mana(src)).pip));
        touchgfx::Unicode::snprintf(cmdrRowBuf[r], sizeof(cmdrRowBuf[r]) / sizeof(cmdrRowBuf[r][0]), "%d", dmg);
        cmdrRowValue[r].setColor(dmg >= kCommanderLethal ? lethalColour() : kWhite);
    }
    cmdrCursor.setPosition(44, kCmdrTop + kCmdrStep * mCmdrRow, 152, 42);
    cmdr.invalidate();
}


// The menu

void MainView::openMenu()
{
    presenter->save();
    mMenuOpen   = true;
    // Commander is first, so in a game at 40 it is the chord and top right.
    mMenuCursor = presenter->game().hasCommander() ? ROW_COMMANDER : ROW_NEW_GAME;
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
        case ROW_PLAYERS:
            presenter->cyclePlayers();
            showMenu();
            break;
        case ROW_START:
            presenter->cycleStartLife();
            showMenu();
            break;
        case ROW_COLOURS:
            closeMenu();
            openPicker();
            break;
        case ROW_COMMANDER:
            if (presenter->game().hasCommander()) {
                closeMenu();
                // The chosen seat is the one just hit: the screen counts the
                // damage it has taken. With two, the last one looked at.
                openCommander(isTable() ? mSelected : mCmdrPlayer);
            }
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

    touchgfx::Unicode::snprintf(menuRow2Buffer, MENUROW2_SIZE, "%d", game.nextPlayers());
    touchgfx::Unicode::snprintf(menuRow3Buffer, MENUROW3_SIZE, "%d", game.startLife());

    // Commander damage is counted only in games that started at 40.
    menuRow0.setColor(game.hasCommander() ? kWhite : kDark);

    menuCursor.setY(menuRow0.getY() - 2 + mMenuCursor * (menuRow1.getY() - menuRow0.getY()));
    menu.invalidate();
}

#ifndef MAINVIEW_HPP
#define MAINVIEW_HPP

#include <gui_generated/main_screen/MainViewBase.hpp>
#include <gui/main_screen/MainPresenter.hpp>

#include <touchgfx/containers/Container.hpp>
#include <touchgfx/widgets/Box.hpp>
#include <touchgfx/widgets/BoxWithBorder.hpp>
#include <touchgfx/widgets/Image.hpp>
#include <touchgfx/widgets/TextArea.hpp>
#include <touchgfx/widgets/TextAreaWithWildcard.hpp>

/**
 * @brief The life counter.
 *
 * Two players: player 1 on the left half, player 2 on the right, each worked
 * by the two buttons on their side.
 * - Top button +1, bottom button -1, counted as the button goes down. Held,
 *   it goes on in fives: 5, 10, 15...
 *
 * Three or four players: the screen is a table, one corner per seat (with
 * three, the third seat has the bottom half), and one seat is chosen at a time.
 * - Top left +1, bottom left -1 to the chosen seat, held as above.
 * - Top right chooses the next seat round the table, bottom right the one
 *   before. Bottom right held opens commander damage for the chosen seat.
 *
 * Either way:
 * - Top left and bottom right together open the menu, where the top right
 *   button chooses, the left buttons move and the bottom right one goes back.
 * - The app opens on the colour picker (and so does a new game). With two
 *   players each steps through the colours with their own buttons; at a table
 *   the left buttons step the chosen seat's colour and the right ones choose
 *   the seat. The same two buttons together start the game.
 * - In games that start at 40, the commander damage screen counts the damage
 *   each player has taken from each other player's commander.
 *
 * The two-player screen is drawn in the Designer; the table and the commander
 * damage screen are built here, since their layout depends on the players.
 */
class MainView : public MainViewBase
{
public:
    MainView();
    virtual ~MainView() {}

    void setupScreen() override;
    void tearDownScreen() override;

    void handleKeyEvent(uint8_t key) override;
    void handleTickEvent() override;

    /** @brief Draw the game as the model has it now. */
    void showGame();

private:
    /// The four buttons, in the order of kButtons.
    static constexpr uint8_t kButtonCount = 4;
    static constexpr uint8_t kL1 = 0;      ///< Index of top left in mHold
    static constexpr uint8_t kR1 = 2;
    static constexpr uint8_t kR2 = 3;

    /// Ticks (10 a second) a button is held before it starts stepping by
    /// kHoldStep, and between steps after that.
    static constexpr uint8_t kHoldStart   = 6;
    static constexpr uint8_t kHoldRepeat  = 5;
    static constexpr int16_t kHoldStep    = 5;

    static constexpr uint8_t kMenuRows    = 6;
    static constexpr uint8_t kLogRows     = 3;
    static constexpr uint8_t kCmdrRows    = ManaLife::kMaxPlayers - 1;

    struct Hold {
        bool    down      = false;
        bool    seen      = false;  ///< Its press came (the simulator's keyboard sends only clicks)
        int8_t  player    = -1;     ///< Whose total or colour its press moved
        int8_t  picked    = 0;      ///< The colour step its press made in the picker
        bool    counted   = false;  ///< Its press moved a total
        bool    cancelled = false;  ///< Half of a chord, or a hold that did something else
        uint8_t ticks     = 0;
        uint8_t holdSteps = 0;      ///< Steps of five taken while held

        /** @brief How far this press has moved its total, in all. */
        int16_t steps() const { return holdSteps == 0 ? 1 : kHoldStep * holdSteps; }
    };

    /// One seat at a table of three or four.
    struct Seat {
        touchgfx::Box                     bg;
        touchgfx::Image                   pip;
        touchgfx::TextAreaWithOneWildcard delta;    ///< In the pip's place while keying in
        touchgfx::TextAreaWithOneWildcard mark;     ///< Most commander damage taken
        touchgfx::TextAreaWithOneWildcard life;
        touchgfx::Box                     bar;      ///< Under the chosen seat
        touchgfx::TextAreaWithOneWildcard line;     ///< The newest changes
        touchgfx::Image                   pickPip;
        touchgfx::TextAreaWithOneWildcard pickName;

        touchgfx::Unicode::UnicodeChar lifeBuf[5];
        touchgfx::Unicode::UnicodeChar deltaBuf[6];
        touchgfx::Unicode::UnicodeChar markBuf[5];
        touchgfx::Unicode::UnicodeChar lineBuf[16];
        touchgfx::Unicode::UnicodeChar nameBuf[8];
    };

    Hold    mHold[kButtonCount];
    bool    mChordFired = false;   ///< Until every button is up again
    bool    mPicking    = true;    ///< The colour picker is up
    bool    mMenuOpen   = false;
    bool    mCmdrOpen   = false;   ///< The commander damage screen is up
    uint8_t mMenuCursor = 0;
    uint8_t mSelected   = 0;       ///< The chosen seat at a table
    uint8_t mCmdrPlayer = 0;       ///< Whose damage the commander screen shows
    uint8_t mCmdrRow    = 0;       ///< Which other player's commander is chosen
    uint8_t mTableFor   = 0;       ///< The player count the table is laid out for

    // The table.
    touchgfx::Container table;
    Seat                mSeats[ManaLife::kMaxPlayers];
    touchgfx::Box       tableLineV;
    touchgfx::Box       tableLineH;
    touchgfx::TextArea  tablePlus;
    touchgfx::TextArea  tableMinus;

    // Two players' commander damage marks, by their pips.
    touchgfx::TextAreaWithOneWildcard markLeft;
    touchgfx::TextAreaWithOneWildcard markRight;
    touchgfx::Unicode::UnicodeChar    markLeftBuf[5];
    touchgfx::Unicode::UnicodeChar    markRightBuf[5];

    // The commander damage screen.
    touchgfx::Container               cmdr;
    touchgfx::Box                     cmdrBg;
    touchgfx::Box                     cmdrBand;
    touchgfx::TextArea                cmdrTitle;
    touchgfx::Image                   cmdrSeat;
    touchgfx::Image                   cmdrPip;
    touchgfx::TextAreaWithOneWildcard cmdrLife;
    touchgfx::Unicode::UnicodeChar    cmdrLifeBuf[5];
    touchgfx::BoxWithBorder           cmdrCursor;
    touchgfx::Image                   cmdrRowSeat[kCmdrRows];
    touchgfx::Image                   cmdrRowPip[kCmdrRows];
    touchgfx::TextAreaWithOneWildcard cmdrRowValue[kCmdrRows];
    touchgfx::Unicode::UnicodeChar    cmdrRowBuf[kCmdrRows][4];
    touchgfx::TextArea                cmdrPlus;
    touchgfx::TextArea                cmdrMinus;
    touchgfx::Image                   cmdrNext;
    touchgfx::TextArea                cmdrDone;

    bool isTable() const;

    void pressAction(uint8_t button);
    void chord();
    void menuKey(uint8_t key);
    void cmdrKey(uint8_t button);
    void selectSeat(int8_t step);

    void openPicker();
    void closePicker();
    void showPicker();

    void openMenu();
    void closeMenu();
    void showMenu();
    void chooseMenuRow();

    void openCommander(uint8_t player);
    void closeCommander();
    void showCommander();
    uint8_t cmdrSource(uint8_t row) const;

    void showSide(uint8_t player);
    void showLog();
    void showMark(touchgfx::TextAreaWithOneWildcard &mark, touchgfx::Unicode::UnicodeChar *buf,
                  uint16_t size, uint8_t player);

    void buildTable();
    void layoutTable(uint8_t players);
    void showSeat(uint8_t seat);
    void buildCommander();

    touchgfx::TextAreaWithOneWildcard *logText(uint8_t row, uint8_t player);
};

#endif // MAINVIEW_HPP

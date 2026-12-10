#ifndef MAINVIEW_HPP
#define MAINVIEW_HPP

#include <gui_generated/main_screen/MainViewBase.hpp>
#include <gui/main_screen/MainPresenter.hpp>

/**
 * @brief The life counter: player 1 on the left half, player 2 on the right,
 *        each worked by the two buttons on their side.
 *
 * - Top button +1, bottom button -1, counted as the button goes down. Held,
 *   it goes on in fives: 5, 10, 15...
 * - Top left and bottom right together open the menu, where the top right
 *   button chooses, the left buttons move and the bottom right one goes back.
 * - The app opens on the colour picker (and so does a new game): each player
 *   steps through the colours with their own buttons, and the same two
 *   buttons together start the game.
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
    static constexpr uint8_t kR2 = 3;      ///< Index of bottom right in mHold

    /// Ticks (10 a second) a button is held before it starts stepping by
    /// kHoldStep, and between steps after that.
    static constexpr uint8_t kHoldStart   = 6;
    static constexpr uint8_t kHoldRepeat  = 5;
    static constexpr int16_t kHoldStep    = 5;

    static constexpr uint8_t kMenuRows    = 5;
    static constexpr uint8_t kLogRows     = 3;

    struct Hold {
        bool    down      = false;
        bool    seen      = false;  ///< Its press came (the simulator's keyboard sends only clicks)
        int8_t  picked    = 0;      ///< The colour step its press made in the picker
        bool    counted   = false;  ///< Its press moved a total
        bool    cancelled = false;  ///< Half of a chord: it counts for nothing
        uint8_t ticks     = 0;
        uint8_t holdSteps = 0;      ///< Steps of five taken while held

        /** @brief How far this press has moved its total, in all. */
        int16_t steps() const { return holdSteps == 0 ? 1 : kHoldStep * holdSteps; }
    };

    Hold    mHold[kButtonCount];
    bool    mChordFired = false;   ///< Until every button is up again
    bool    mPicking    = true;    ///< The colour picker is up
    bool    mMenuOpen   = false;
    uint8_t mMenuCursor = 0;

    void chord();
    void menuKey(uint8_t key);

    void pickKey(uint8_t button);
    void openPicker();
    void closePicker();
    void showPicker();

    void openMenu();
    void closeMenu();
    void showMenu();
    void chooseMenuRow();

    void showSide(uint8_t player);
    void showLog();

    touchgfx::TextAreaWithOneWildcard *logText(uint8_t row, uint8_t player);
};

#endif // MAINVIEW_HPP

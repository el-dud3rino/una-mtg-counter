#ifndef MODEL_HPP
#define MODEL_HPP

#include "touchgfx/UIEventListener.hpp"

#include "SDK/Kernel/Kernel.hpp"
#include "SDK/Interfaces/IGuiLifeCycleCallback.hpp"
#include "SDK/Interfaces/ICustomMessageHandler.hpp"

#include "Game.hpp"

class FrontendApplication;
class ModelListener;

/**
 * @brief Holds the game for the screen, and keeps the service's copy on file
 *        up to date.
 *
 * The game is saved whenever a change is committed to the log, when a setting
 * changes, and before the app is suspended or exits, so at most the run of
 * presses still being keyed in is ever lost.
 */
class Model : public touchgfx::UIEventListener,
              public SDK::Interface::IGuiLifeCycleCallback,
              public SDK::Interface::ICustomMessageHandler
{
public:
    Model();

    void bind(ModelListener *listener)
    {
        modelListener = listener;
    }

    FrontendApplication &application();

    /** @brief One GUI tick: commits changes left alone long enough. */
    void tick();

    ManaLife::Game &game() { return mGame; }

    /** @brief A player's buttons were pressed. */
    void adjust(uint8_t player, int16_t delta);

    /** @brief Commander damage to @p player from @p source's commander (and life with it). */
    void adjustCommander(uint8_t player, uint8_t source, int16_t delta);

    /** @brief Commit what is being keyed in and save. */
    void save();

    /** @brief Save, then leave the app. */
    void exitApp();

protected:
    ModelListener     *modelListener;
    const SDK::Kernel &mKernel;
    ManaLife::Game     mGame;

    /// Set at the first press. A saved game arriving after that is not
    /// adopted: it would undo what was just keyed in.
    bool mTouched  = false;
    bool mRedraw   = false;

    void changed();

    // IGuiLifeCycleCallback
    void onStart() override;
    void onResume() override;
    void onSuspend() override;
    void onStop() override;

    // ICustomMessageHandler
    bool customMessageHandler(SDK::MessageBase *message) override;
};

#endif // MODEL_HPP

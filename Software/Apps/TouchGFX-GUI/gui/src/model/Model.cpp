#include <gui/model/Model.hpp>
#include <gui/model/ModelListener.hpp>
#include <gui/common/FrontendApplication.hpp>

#include "SDK/Kernel/KernelProviderGUI.hpp"
#include "SDK/Messages/MessageGuard.hpp"
#include "SDK/Port/TouchGFX/TouchGFXCommandProcessor.hpp"

#include "Commands.hpp"

#define LOG_MODULE_PRX      "Model"
#define LOG_MODULE_LEVEL    LOG_LEVEL_INFO
#include "SDK/UnaLogger/Logger.h"

Model::Model()
    : modelListener(nullptr)
    , mKernel(SDK::KernelProviderGUI::GetInstance().getKernel())
{
    SDK::TouchGFXCommandProcessor::GetInstance().setAppLifeCycleCallback(this);
    SDK::TouchGFXCommandProcessor::GetInstance().setCustomMessageHandler(this);
}

FrontendApplication &Model::application()
{
    return *static_cast<FrontendApplication*>(touchgfx::Application::getInstance());
}

void Model::tick()
{
    if (mGame.tick()) {
        save();
        changed();
    }

    if (mRedraw) {
        mRedraw = false;
        application().invalidate();
    }
}

void Model::adjust(uint8_t player, int16_t delta)
{
    mTouched = true;
    mGame.adjust(player, delta);
    changed();
}

void Model::adjustCommander(uint8_t player, uint8_t source, int16_t delta)
{
    mTouched = true;
    if (mGame.adjustCommander(player, source, delta) != 0) {
        changed();
    }
}

void Model::save()
{
    mGame.commitAll();
    SDK::send_msg<CustomMessage::SaveGame>(mKernel, mGame.state());
}

void Model::changed()
{
    if (modelListener) {
        modelListener->onGameChanged();
    }
}

void Model::exitApp()
{
    save();

    SDK::TouchGFXCommandProcessor::GetInstance().setAppLifeCycleCallback(nullptr);
    SDK::TouchGFXCommandProcessor::GetInstance().setCustomMessageHandler(nullptr);

    // No return on the watch. In the simulator this only sets a flag, and the
    // current frame runs to its end.
    mKernel.sys.exit();
}


// IGuiLifeCycleCallback

void Model::onStart()
{
    LOG_INFO("started\n");
}

void Model::onResume()
{
    // Whatever the kernel drew while the app was away is still on the panel.
    mRedraw = true;
}

void Model::onSuspend()
{
    // The run being keyed in goes into the log now, not after the app returns.
    if (mGame.commitAll()) {
        changed();
    }
    SDK::send_msg<CustomMessage::SaveGame>(mKernel, mGame.state());
}

void Model::onStop()
{
    LOG_INFO("stopped\n");
}


// ICustomMessageHandler

bool Model::customMessageHandler(SDK::MessageBase *message)
{
    if (!message) {
        return false;
    }

    switch (message->getType()) {
        case CustomMessage::SAVED_GAME: {
            auto *msg = static_cast<CustomMessage::SavedGame*>(message);
            if (msg->found && !mTouched && mGame.restore(msg->state)) {
                LOG_INFO("saved game restored\n");
                changed();
            }
        } break;

        default:
            break;
    }
    return true;
}

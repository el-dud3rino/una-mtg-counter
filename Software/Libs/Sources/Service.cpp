#include "Service.hpp"
#include "Commands.hpp"

#include "SDK/Messages/MessageGuard.hpp"

#define LOG_MODULE_PRX      "Service"
#define LOG_MODULE_LEVEL    LOG_LEVEL_INFO
#include "SDK/UnaLogger/Logger.h"

Service::Service(SDK::Kernel &kernel)
    : mKernel(kernel)
    , mStore(kernel.fs)
{}

void Service::run()
{
    LOG_INFO("thread started\n");

    while (true) {
        SDK::MessageBase *msg;
        if (!mKernel.comm.getMessage(msg, 1000)) {
            continue;
        }

        switch (msg->getType()) {
            case SDK::MessageType::COMMAND_APP_STOP:
                // The last message: release it, and the thread ends.
                mKernel.comm.releaseMessage(msg);
                LOG_INFO("thread stopped\n");
                return;

            case SDK::MessageType::COMMAND_APP_NOTIF_GUI_RUN:
                sendSavedGame();
                break;

            case CustomMessage::SAVE_GAME:
                save(static_cast<CustomMessage::SaveGame*>(msg)->state);
                break;

            default:
                break;
        }

        mKernel.comm.releaseMessage(msg);
    }
}

void Service::sendSavedGame()
{
    ManaLife::GameState state {};
    bool found = mStore.load(state);
    LOG_INFO("saved game %s\n", found ? "found" : "not found");
    SDK::send_msg<CustomMessage::SavedGame>(mKernel, found, state);
}

void Service::save(const ManaLife::GameState &state)
{
    if (!mStore.save(state)) {
        LOG_ERROR("could not save the game\n");
    }
}

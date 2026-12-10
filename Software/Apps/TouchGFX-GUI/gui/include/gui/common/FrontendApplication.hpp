#ifndef FRONTENDAPPLICATION_HPP
#define FRONTENDAPPLICATION_HPP

#include <gui_generated/common/FrontendApplicationBase.hpp>
#include "SDK/Port/TouchGFX/TouchGFXCommandProcessor.hpp"

class FrontendHeap;

#if defined(SIMULATOR)
#include "SDK/Simulator/Kernel/Kernel.hpp"
#endif

using namespace touchgfx;

class FrontendApplication : public FrontendApplicationBase
{
public:
    FrontendApplication(Model& m, FrontendHeap& heap);
    virtual ~FrontendApplication() { }

    virtual void handleTickEvent()
    {
#if defined(SIMULATOR)
        SDK::Simulator::KernelHolder::Get().tick();
        bool stopRequest = SDK::TouchGFXCommandProcessor::GetInstance().waitForFrameTick();
        if (stopRequest) {
			SDK::Simulator::KernelHolder::Get().markAsStopped();
            return;
        }
#endif
        SDK::TouchGFXCommandProcessor::GetInstance().callCustomMessageHandler();

        // TouchGFX samples one key code per frame, and at 10 frames a second
        // that is too slow for a life counter: every click is three codes
        // (press, click, release), and the kernel's queue drops the oldest
        // once 16 wait. Take every code that is in, each frame.
        uint8_t key = 0;
        while (SDK::TouchGFXCommandProcessor::GetInstance().getKeySample(key)) {
            handleKeyEvent(key);
        }
#if defined(SIMULATOR)
        // The simulator hands its keys (script and keyboard) to TouchGFX
        // through the HAL instead, also one a frame: take those all too, so
        // it behaves as the watch does.
        while (touchgfx::HAL::getInstance()->sampleKey(key)) {
            handleKeyEvent(key);
        }
#endif

        model.tick();
        FrontendApplicationBase::handleTickEvent();
    }

    // Get keys event in Model to simulate backend actions 
    void handleKeyEvent(uint8_t key)
    {
#if defined(SIMULATOR)
        if (SDK::Simulator::KernelHolder::Get().keyFilter(key)) {
            model.handleKeyEvent(key);
            FrontendApplicationBase::handleKeyEvent(key);
        }
#else
        model.handleKeyEvent(key);
        FrontendApplicationBase::handleKeyEvent(key);
#endif
    }

private:
};

#endif // FRONTENDAPPLICATION_HPP

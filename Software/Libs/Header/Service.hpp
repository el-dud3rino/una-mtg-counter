#ifndef SERVICE_HPP
#define SERVICE_HPP

#include "SDK/Kernel/KernelProviderService.hpp"

#include "GameStore.hpp"

/**
 * @brief The background half of Mana Life: it keeps the game in a file.
 *
 * The GUI owns the game while it runs. The service only hands it the saved
 * game when it starts and writes each state the GUI sends.
 */
class Service
{
public:
    explicit Service(SDK::Kernel &kernel);

    void run();

private:
    SDK::Kernel        &mKernel;
    ManaLife::GameStore mStore;

    void sendSavedGame();
    void save(const ManaLife::GameState &state);
};

#endif // SERVICE_HPP

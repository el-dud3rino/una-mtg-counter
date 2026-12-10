/**
 ******************************************************************************
 * @file    GameStore.hpp
 * @brief   Keeps the game in the app's files, so closing the app mid-game
 *          loses nothing.
 ******************************************************************************
 */

#ifndef GAME_STORE_HPP
#define GAME_STORE_HPP

#include "Game.hpp"
#include "SDK/Interfaces/IFileSystem.hpp"

namespace ManaLife {

class GameStore {
public:
    static constexpr const char *kFile    = "game.bin";
    static constexpr const char *kNewFile = "game.new";

    explicit GameStore(SDK::Interface::IFileSystem &fs) : mFs(fs) {}

    /**
     * @brief Read the saved game.
     * @return false, leaving @p out as it was, if there is none or it is not
     *         one this build can use.
     */
    bool load(GameState &out);

    /**
     * @brief Save the game.
     *
     * Written to kNewFile and then moved over kFile, so a write cut short
     * leaves the last good save in place. If the move itself is cut short,
     * load() finds the game in kNewFile.
     */
    bool save(const GameState &state);

private:
    SDK::Interface::IFileSystem &mFs;

    bool readFrom(const char *path, GameState &out);
};

} // namespace ManaLife

#endif // GAME_STORE_HPP

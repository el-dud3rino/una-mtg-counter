/**
 ******************************************************************************
 * @file    Commands.hpp
 * @brief   Messages between the Mana Life service and its GUI.
 ******************************************************************************
 */

#ifndef COMMANDS_HPP
#define COMMANDS_HPP

#include "SDK/Messages/MessageBase.hpp"
#include "SDK/Messages/MessageTypes.hpp"

#include "Game.hpp"

#include <cstdint>

#pragma pack(push, 4)

namespace CustomMessage {

// Service --> GUI
constexpr SDK::MessageType::Type SAVED_GAME = 0x00000001;

// GUI --> Service
constexpr SDK::MessageType::Type SAVE_GAME  = 0x00000010;

/**
 * @brief Service to GUI, once the GUI runs: the game saved last time.
 *
 * Always sent, so the GUI knows the answer is in: @c found is 0 when there was
 * no save it could use, and the GUI keeps its fresh game.
 */
struct SavedGame : public SDK::MessageBase {
    uint8_t             found;
    ManaLife::GameState state;

    SavedGame()
        : SDK::MessageBase(SAVED_GAME)
        , found(0)
        , state {}
    {}

    SavedGame(bool found, const ManaLife::GameState &state)
        : SavedGame()
    {
        this->found = found ? 1 : 0;
        this->state = state;
    }
};

/** @brief GUI to service: write this game to the app's files. */
struct SaveGame : public SDK::MessageBase {
    ManaLife::GameState state;

    SaveGame()
        : SDK::MessageBase(SAVE_GAME)
        , state {}
    {}

    explicit SaveGame(const ManaLife::GameState &state)
        : SaveGame()
    {
        this->state = state;
    }
};

// The kernel's message pools top out at 256 bytes and an oversized send is
// dropped silently; the simulator allocates with new[] and would not show it.
// The header is 40 bytes in a 64-bit build, so the payload stays under 216.
static_assert(sizeof(SavedGame) <= 256, "SavedGame must fit the largest kernel message pool");
static_assert(sizeof(SaveGame) <= 256, "SaveGame must fit the largest kernel message pool");

} // namespace CustomMessage

#pragma pack(pop)

#endif // COMMANDS_HPP

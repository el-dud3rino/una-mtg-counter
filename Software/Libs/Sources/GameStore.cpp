#include "GameStore.hpp"

#include <cstring>

namespace ManaLife {

bool GameStore::load(GameState &out)
{
    return readFrom(kFile, out) || readFrom(kNewFile, out);
}

bool GameStore::readFrom(const char *path, GameState &out)
{
    auto file = mFs.file(path);
    if (!file || !file->open(false)) {
        return false;
    }

    GameState state {};
    size_t    got = 0;
    bool      ok  = file->read(reinterpret_cast<char*>(&state), sizeof(state), got);
    file->close();

    // Exactly one GameState, of this build's layout: anything else is from
    // another version or cut short, and a fresh game beats a corrupt one.
    if (!ok || got != sizeof(state) || !Game::isValid(state)) {
        return false;
    }

    out = state;
    return true;
}

bool GameStore::save(const GameState &state)
{
    {
        auto file = mFs.file(kNewFile);
        if (!file || !file->open(true, true)) {
            return false;
        }
        size_t put = 0;
        bool   ok  = file->write(reinterpret_cast<const char*>(&state), sizeof(state), put);
        ok = file->close() && ok;
        if (!ok || put != sizeof(state)) {
            return false;
        }
    }

    // FatFs will not rename onto a file that exists.
    if (mFs.exist(kFile) && !mFs.remove(kFile)) {
        return false;
    }
    return mFs.rename(kNewFile, kFile);
}

} // namespace ManaLife

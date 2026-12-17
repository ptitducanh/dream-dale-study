#pragma once

#include <optional>
#include <string>
#include <string_view>

#include "economy.h"

namespace hv {

// What a save holds beyond the economy: where the player stood and when the save was written (for offline catch-up).
struct SaveFile {
    // 2: the staged valley (north path, west woods and north fields plots). A version 1 save still loads: its quest
    // index is mapped onto the longer chain and the new plots before that quest count as built.
    int version = 2;
    GameState state;
    float playerX = 0.f, playerZ = 0.f;
    double savedAt = 0.0;  // unix seconds
    std::string questId;   // written by the game: the current goal's id, or "done"; read back by parseSave
};

std::string serializeSave(const SaveFile& save);

// nullopt (with `why`) on malformed JSON, a wrong version, or values that break the economy's invariants (negative
// counts, unknown items or buildings, a quest index out of range). Unknown keys are ignored.
std::optional<SaveFile> parseSave(std::string_view text, const Content& content, std::string* why = nullptr);

// Seconds of offline progress to simulate: 0 for a clock that went backwards or a missing time, capped at the
// content's maximum.
double offlineSeconds(double savedAt, double now, double maxSeconds);

}  // namespace hv

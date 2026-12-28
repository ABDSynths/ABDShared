#pragma once
#include "SynthCore/ChordEngine.h"

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>

namespace ABD
{
/**
 * @brief Contrato hardware DeepMind 12 / AbyssMind para abd::synth::ChordEngine.
 * Mapea los 8 tipos del modo Chord hardware (`Memory`, `Major`, `Minor`, `Aug`,
 * `Dim`, `Sus2`, `Sus4`, `7th`), captura de Chord Memory y mapeo Poly-Chord
 * sobre el motor canónico aséptico de ABDShared::SynthCore.
 */
class DeepMindChordAdapter
{
  public:
    DeepMindChordAdapter() noexcept
    {
        // Default hardware Memory intervals before user capture: [0, 4, 7, 12, 16, 19]
        hasCapturedMemory_ = true;
        memoryIntervals_ = {0, 4, 7, 12, 16, 19, -1, -1, -1, -1, -1, -1};
        memoryIntervalCount_ = 6;
    }

    /** Captura notas pulsadas como intervalos relativos respecto a `rootNote`. */
    bool captureMemory(std::uint8_t rootNote, const std::uint8_t *notes, std::size_t count) noexcept
    {
        if (notes == nullptr || count == 0)
            return false;
        std::uint8_t n = 0;
        for (std::size_t i = 0; i < count && n < abd::synth::kChordMaxNotes; ++i)
        {
            const int iv = static_cast<int>(notes[i]) - static_cast<int>(rootNote);
            if (iv >= 0 && iv <= 127)
                memoryIntervals_[n++] = static_cast<std::int8_t>(iv);
        }
        if (n == 0)
            return false;
        memoryIntervalCount_ = n;
        hasCapturedMemory_ = true;
        return memory_.capture(0, notes, count);
    }

    /** Expande `rootNote` según el tipo de acorde DeepMind 12 (0=Memory, 1..7 presets). */
    [[nodiscard]] abd::synth::ChordNotes expandForRoot(std::uint8_t rootNote, int deepMindType) const noexcept
    {
        const int type = std::clamp(deepMindType, 0, 7);
        if (type == 0)
        {
            return abd::synth::ChordEngine::expandIntervals(rootNote, memoryIntervals_.data(), memoryIntervalCount_);
        }
        static constexpr abd::synth::ChordQuality kQualities[7] = {
            abd::synth::ChordQuality::Major,  // 1
            abd::synth::ChordQuality::Minor,  // 2
            abd::synth::ChordQuality::Aug,    // 3
            abd::synth::ChordQuality::Dim,    // 4
            abd::synth::ChordQuality::Sus2,   // 5
            abd::synth::ChordQuality::Sus4,   // 6
            abd::synth::ChordQuality::Dom7    // 7
        };
        return abd::synth::ChordEngine::generateChordNotes(
            rootNote, kQualities[type - 1], abd::synth::ChordVoicing::Close, 0);
    }

    [[nodiscard]] bool hasCapturedMemory() const noexcept
    {
        return hasCapturedMemory_;
    }

    /** Acceso al motor/memoria extendidos para modo AbyssMind ampliado (10 escalas, 29 cualidades, strum). */
    [[nodiscard]] abd::synth::ChordEngine &engine() noexcept
    {
        return engine_;
    }
    [[nodiscard]] const abd::synth::ChordEngine &engine() const noexcept
    {
        return engine_;
    }
    [[nodiscard]] abd::synth::ChordMemory &memory() noexcept
    {
        return memory_;
    }
    [[nodiscard]] const abd::synth::ChordMemory &memory() const noexcept
    {
        return memory_;
    }

  private:
    abd::synth::ChordEngine engine_ {};
    abd::synth::ChordMemory memory_ {};
    std::array<std::int8_t, abd::synth::kChordMaxNotes> memoryIntervals_ {};
    std::uint8_t memoryIntervalCount_ {0};
    bool hasCapturedMemory_ {false};
};
}  // namespace ABD

#pragma once
/**
 * @file Matrix6kSysExCodec.h
 * @brief Clean-room Oberheim Matrix-6 / Matrix-1000 SysEx codec (zero heap, RT-safe).
 *
 * Supports Single Patch Dump (opcodes 0x01 / 0x0D, 275 bytes), Remote Parameter Edit (0x06),
 * and Matrix Modulation Bus Edit (0x0B).
 */

#include <array>
#include <cstddef>
#include <cstdint>

#include "Matrix6kPatch.h"

namespace abd::matrix6k::dsp
{

inline constexpr std::size_t kMatrixPatchBytes = 134u;
inline constexpr std::size_t kMatrixSingleSysExLen = 275u;

void patchToRawBytes134(const Matrix6kPatch& patch, std::array<std::uint8_t, kMatrixPatchBytes>& out) noexcept;
void rawBytes134ToPatch(const std::array<std::uint8_t, kMatrixPatchBytes>& in, Matrix6kPatch& patch) noexcept;

std::size_t encodeSinglePatchSysEx(const Matrix6kPatch& patch, std::uint8_t patchNumber,
                                   std::uint8_t opcode, std::uint8_t* outBuffer275) noexcept;

bool decodeSinglePatchSysEx(const std::uint8_t* data, std::size_t length,
                            Matrix6kPatch& outPatch, int* outSlot = nullptr) noexcept;

bool applyRemoteParamEdit(Matrix6kPatch& patch, std::uint8_t paramNumber, std::uint8_t value) noexcept;
bool applyMatrixBusEdit(Matrix6kPatch& patch, std::uint8_t bus, std::uint8_t src,
                        std::uint8_t amount7Bit, std::uint8_t dst) noexcept;

} // namespace abd::matrix6k::dsp

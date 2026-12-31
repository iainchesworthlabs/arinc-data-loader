// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <cstddef>
#include <cstdint>
#include <expected>
#include <span>
#include <string_view>

namespace adl::slot_target
{

// The error is the reason, in words for the data loader's operator. It must last until the
// operation ends; a string literal does.
using SlotResult = std::expected<void, std::string_view>;

// The place in flash that holds one program image: a partition that the running program (the
// loader) is not in. The calls come in the order begin, write, finish, select. discard() can come
// after begin().
//
// The rule an implementation keeps: from begin() until select() succeeds, a restart, whatever
// caused it, starts the loader again and never an image that is not complete and verified.
class ImageSlot
{
public:
    virtual ~ImageSlot() = default;

    [[nodiscard]] virtual std::uint64_t capacity() const noexcept = 0;

    // An image is about to be written. What was in the slot is lost from here.
    [[nodiscard]] virtual SlotResult begin() noexcept = 0;
    // The next bytes of the image. Called on the protocol's thread for each datagram, so it has to
    // return well inside the TFTP time-out of 2 seconds: erase as the image grows, not all at once.
    [[nodiscard]] virtual SlotResult write(std::span<const std::byte> bytes) noexcept = 0;
    // All of it is written: checks the image, and its signature where images are signed.
    [[nodiscard]] virtual SlotResult finish() noexcept = 0;
    // Makes what was written since begin() impossible to start.
    virtual void discard() noexcept = 0;

    // The next restart starts the image in the slot. Fails if that image is not sound.
    [[nodiscard]] virtual SlotResult select() noexcept = 0;

    // The slot holds a complete image that passes the checks finish() makes.
    [[nodiscard]] virtual bool sound() noexcept = 0;
    // A restart was told to start the loader. False when the loader runs only because the image in
    // the slot could not start.
    [[nodiscard]] virtual bool loader_selected() noexcept = 0;
};

} // namespace adl::slot_target

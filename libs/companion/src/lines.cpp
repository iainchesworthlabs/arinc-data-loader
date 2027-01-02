// SPDX-License-Identifier: GPL-3.0-or-later
#include "adl/companion/lines.hpp"

#include <utility>

namespace adl::companion
{

void LineReader::end_line()
{
    if (!overlong_ && !pending_.empty() && pending_.back() == '\r')
    {
        pending_.pop_back();
    }
    Line line;
    if (overlong_ || pending_.size() > max_length_)
    {
        line.too_long = true;
    }
    else
    {
        line.text = std::move(pending_);
    }
    pending_.clear();
    overlong_ = false;
    complete_.push_back(std::move(line));
}

void LineReader::feed(std::string_view bytes)
{
    while (!bytes.empty())
    {
        const std::size_t line_feed = bytes.find('\n');
        const std::string_view piece = bytes.substr(0, line_feed);
        if (!overlong_)
        {
            // One byte over the limit is kept, because it may be the carriage return that ends the line.
            if (pending_.size() + piece.size() > max_length_ + 1)
            {
                overlong_ = true;
                pending_.clear();
            }
            else
            {
                pending_.append(piece);
            }
        }
        if (line_feed == std::string_view::npos)
        {
            return;
        }
        end_line();
        bytes.remove_prefix(line_feed + 1);
    }
}

void LineReader::finish()
{
    if (overlong_ || !pending_.empty())
    {
        end_line();
    }
}

std::optional<Line> LineReader::next()
{
    if (complete_.empty())
    {
        return std::nullopt;
    }
    Line line = std::move(complete_.front());
    complete_.pop_front();
    return line;
}

} // namespace adl::companion

// SPDX-FileCopyrightText: 2026 The OpenCinema Authors
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include <QString>

#include <expected>
#include <utility>

namespace oc {

// Expected failures travel as values, never as exceptions.
struct Error
{
    enum class Code {
        Unknown,
        NotFound,
        InvalidArgument,
        Unsupported,
        Engine,
        Cancelled,
        Timeout,
    };

    Code code = Code::Unknown;
    QString message;
};

template<typename T>
using Result = std::expected<T, Error>;

inline std::unexpected<Error> fail(Error::Code code, QString message)
{
    return std::unexpected<Error>(Error{code, std::move(message)});
}

} // namespace oc

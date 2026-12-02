/*
 * Deskflow -- mouse and keyboard sharing utility
 * SPDX-FileCopyrightText: (C) 2026 Deskflow Developers
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#pragma once

#include "base/Event.h"

#include <optional>
#include <string>

namespace deskflow::server {

class Config;

//! Event data carrying a configuration pushed by a client
class PushedConfigInfo : public EventData
{
public:
  PushedConfigInfo(std::string sender, std::string text) : m_sender(std::move(sender)), m_text(std::move(text))
  {
    // do nothing
  }
  ~PushedConfigInfo() override = default;

  std::string m_sender; //!< Name of the client that pushed the config
  std::string m_text;   //!< The config, in the text config file format
};

/**
 * @brief Parse and validate a configuration pushed by a client.
 *
 * The config is rejected if it can't be parsed, if it doesn't contain the
 * server's own screen (the server can't run without it), or if it doesn't
 * contain the provider's screen (accepting it would disconnect the provider,
 * leaving no way to push a corrected config).
 *
 * @param text The config text.
 * @param primaryName The server's screen name.
 * @param providerName The screen name of the client allowed to push config.
 * @param out Receives the parsed config when valid; untouched otherwise.
 * @return An error message, or std::nullopt if the config was accepted.
 */
std::optional<std::string> parsePushedConfig(
    const std::string &text, const std::string &primaryName, const std::string &providerName, Config &out
);

} // namespace deskflow::server

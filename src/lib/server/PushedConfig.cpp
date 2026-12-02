/*
 * Deskflow -- mouse and keyboard sharing utility
 * SPDX-FileCopyrightText: (C) 2026 Deskflow Developers
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#include "server/PushedConfig.h"

#include "server/Config.h"

#include <sstream>

namespace deskflow::server {

std::optional<std::string> parsePushedConfig(
    const std::string &text, const std::string &primaryName, const std::string &providerName, Config &out
)
{
  // validate in a scratch config first so a bad push never touches `out`
  Config parsed(nullptr);
  try {
    std::istringstream stream(text);
    stream >> parsed;
  } catch (ServerConfigReadException &e) {
    return std::string("cannot parse config: ") + e.what();
  }

  if (!parsed.isScreen(primaryName)) {
    return "config does not contain this server's screen \"" + primaryName + "\"";
  }

  if (!parsed.isScreen(providerName)) {
    return "config does not contain the provider's screen \"" + providerName + "\"";
  }

  // parse again into `out` (rather than assigning) so it keeps its own event queue
  std::istringstream stream(text);
  stream >> out;
  return std::nullopt;
}

} // namespace deskflow::server

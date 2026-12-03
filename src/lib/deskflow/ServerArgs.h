/*
 * Deskflow -- mouse and keyboard sharing utility
 * SPDX-FileCopyrightText: (C) 2014 - 2020 Symless Ltd.
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#pragma once

#include "ArgsBase.h"
#include "server/Config.h"

#include <memory>

namespace deskflow {

class ServerArgs : public ArgsBase
{
  using Config = deskflow::server::Config;

public:
  ServerArgs();
  ServerArgs(ServerArgs const &src) = default;
  ServerArgs(ServerArgs &&) = default;
  ~ServerArgs() override = default;

  ServerArgs &operator=(ServerArgs const &) = default;
  ServerArgs &operator=(ServerArgs &&) = default;

public:
  std::string m_configFile = "";
  std::shared_ptr<Config> m_config;
  bool m_chkPeerCert = true;

  /// Screen name of the client allowed to push this server's config; empty disables pushing
  std::string m_configProvider = "";

  /// Windows: read off-screen motion from Raw Input instead of re-centring the cursor
  bool m_rawMouseInput = true;

  /// Windows: multiplier applied to Raw Input motion sent to clients
  double m_pointerSpeed = 1.0;
};

} // namespace deskflow

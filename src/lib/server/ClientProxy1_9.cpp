/*
 * Deskflow -- mouse and keyboard sharing utility
 * SPDX-FileCopyrightText: (C) 2026 Deskflow Developers
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#include "server/ClientProxy1_9.h"

#include "base/IEventQueue.h"
#include "base/Log.h"
#include "deskflow/ProtocolUtil.h"
#include "server/PushedConfig.h"

#include <cstring>

ClientProxy1_9::ClientProxy1_9(
    const std::string &name, deskflow::IStream *adoptedStream, Server *server, IEventQueue *events
)
    : ClientProxy1_8(name, adoptedStream, server, events),
      m_events(events)
{
  // do nothing
}

bool ClientProxy1_9::parseMessage(const uint8_t *code)
{
  if (memcmp(code, kMsgDConfig, 4) == 0) {
    return recvConfig();
  }
  return ClientProxy1_8::parseMessage(code);
}

bool ClientProxy1_9::recvConfig()
{
  std::string text;
  if (!ProtocolUtil::readf(getStream(), kMsgDConfig + 4, &text)) {
    return false;
  }

  LOG_DEBUG("received config from \"%s\", %zu bytes", getName().c_str(), text.size());
  auto *info = new deskflow::server::PushedConfigInfo(getName(), std::move(text));
  m_events->addEvent(Event(EventTypes::ClientProxyConfigPushed, getEventTarget(), info));
  return true;
}

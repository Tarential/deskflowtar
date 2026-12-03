/*
 * Deskflow -- mouse and keyboard sharing utility
 * SPDX-FileCopyrightText: (C) 2026 Deskflow Developers
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#pragma once

#include <string>

class EventQueueTimer;
class IEventQueue;

namespace deskflow {

/**
 * @brief Pings the systemd service watchdog from the main event loop.
 *
 * When a systemd unit sets WatchdogSec=, systemd passes WATCHDOG_USEC and
 * NOTIFY_SOCKET and restarts the service if it stops sending WATCHDOG=1.
 * Pinging from an event queue timer means the pings stop whenever the main
 * loop is stuck (e.g. a deadlock), so a hung process gets restarted instead of
 * sitting there alive but useless. Restart=always alone can't do that because
 * a hung process never exits.
 *
 * Does nothing when not run under a systemd watchdog, or on non-Linux systems.
 */
class SystemdWatchdog
{
public:
  explicit SystemdWatchdog(IEventQueue *events);
  ~SystemdWatchdog();

  SystemdWatchdog(const SystemdWatchdog &) = delete;
  SystemdWatchdog &operator=(const SystemdWatchdog &) = delete;

  /**
   * @brief Ping interval in seconds for a watchdog timeout, or 0 if disabled.
   * @param watchdogUsec The WATCHDOG_USEC value (microseconds), possibly null or empty.
   */
  static double pingInterval(const char *watchdogUsec);

private:
  bool notify(const char *state) const;

  IEventQueue *m_events;
  EventQueueTimer *m_timer = nullptr;
  std::string m_socketPath;
};

} // namespace deskflow

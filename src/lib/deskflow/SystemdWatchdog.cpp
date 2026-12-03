/*
 * Deskflow -- mouse and keyboard sharing utility
 * SPDX-FileCopyrightText: (C) 2026 Deskflow Developers
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#include "deskflow/SystemdWatchdog.h"

#include "base/IEventQueue.h"
#include "base/Log.h"

#include <cstdlib>
#include <cstring>

#if defined(__linux__)
#include <sys/socket.h>
#include <sys/un.h>
#include <unistd.h>
#endif

namespace deskflow {

double SystemdWatchdog::pingInterval(const char *watchdogUsec)
{
  if (watchdogUsec == nullptr || *watchdogUsec == '\0') {
    return 0.0;
  }
  char *end = nullptr;
  const unsigned long long usec = std::strtoull(watchdogUsec, &end, 10);
  if (end == watchdogUsec || *end != '\0' || usec == 0) {
    return 0.0;
  }
  // systemd recommends pinging at half the timeout
  return static_cast<double>(usec) / 1e6 / 2.0;
}

SystemdWatchdog::SystemdWatchdog(IEventQueue *events) : m_events(events)
{
#if defined(__linux__)
  const char *socketPath = std::getenv("NOTIFY_SOCKET");
  const double interval = pingInterval(std::getenv("WATCHDOG_USEC"));
  if (socketPath == nullptr || *socketPath == '\0' || interval <= 0.0) {
    return;
  }

  // the watchdog is meant for the service's main process only
  if (const char *pid = std::getenv("WATCHDOG_PID"); pid != nullptr && *pid != '\0') {
    if (std::strtol(pid, nullptr, 10) != static_cast<long>(getpid())) {
      return;
    }
  }

  m_socketPath = socketPath;
  notify("READY=1");
  m_timer = m_events->newTimer(interval, nullptr);
  m_events->addHandler(EventTypes::Timer, m_timer, [this](const auto &) { notify("WATCHDOG=1"); });
  LOG_DEBUG("systemd watchdog enabled, pinging every %.1f seconds", interval);
#endif
}

SystemdWatchdog::~SystemdWatchdog()
{
  if (m_timer != nullptr) {
    m_events->removeHandler(EventTypes::Timer, m_timer);
    m_events->deleteTimer(m_timer);
  }
}

bool SystemdWatchdog::notify(const char *state) const
{
#if defined(__linux__)
  sockaddr_un addr{};
  addr.sun_family = AF_UNIX;
  if (m_socketPath.empty() || m_socketPath.size() >= sizeof(addr.sun_path)) {
    return false;
  }
  std::memcpy(addr.sun_path, m_socketPath.data(), m_socketPath.size());
  // a leading '@' means an abstract socket, whose name starts with a NUL byte
  if (addr.sun_path[0] == '@') {
    addr.sun_path[0] = '\0';
  }
  const auto len = static_cast<socklen_t>(offsetof(sockaddr_un, sun_path) + m_socketPath.size());

  const int fd = socket(AF_UNIX, SOCK_DGRAM | SOCK_CLOEXEC, 0);
  if (fd < 0) {
    return false;
  }
  const auto sent = sendto(fd, state, std::strlen(state), MSG_NOSIGNAL, reinterpret_cast<sockaddr *>(&addr), len);
  close(fd);
  return sent >= 0;
#else
  (void)state;
  return false;
#endif
}

} // namespace deskflow

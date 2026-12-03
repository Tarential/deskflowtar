/*
 * Deskflow -- mouse and keyboard sharing utility
 * SPDX-FileCopyrightText: (C) 2026 Deskflow Developers
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#include "SystemdWatchdogTests.h"

#include "deskflow/SystemdWatchdog.h"

using deskflow::SystemdWatchdog;

void SystemdWatchdogTests::pingInterval_halfTheTimeout()
{
  QCOMPARE(SystemdWatchdog::pingInterval("20000000"), 10.0);
  QCOMPARE(SystemdWatchdog::pingInterval("500000"), 0.25);
}

void SystemdWatchdogTests::pingInterval_disabledWhenMissingOrInvalid()
{
  QCOMPARE(SystemdWatchdog::pingInterval(nullptr), 0.0);
  QCOMPARE(SystemdWatchdog::pingInterval(""), 0.0);
  QCOMPARE(SystemdWatchdog::pingInterval("0"), 0.0);
  QCOMPARE(SystemdWatchdog::pingInterval("abc"), 0.0);
  QCOMPARE(SystemdWatchdog::pingInterval("10s"), 0.0);
}

QTEST_MAIN(SystemdWatchdogTests)

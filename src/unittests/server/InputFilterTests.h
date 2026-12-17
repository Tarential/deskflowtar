/*
 * Deskflow -- mouse and keyboard sharing utility
 * SPDX-FileCopyrightText: (C) 2026 Deskflow Developers
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#include "arch/Arch.h"
#include "base/Log.h"

#include <QTest>

class InputFilterTests : public QObject
{
  Q_OBJECT
private Q_SLOTS:
  void initTestCase();
  void addRuleWhileEnabled_keepsHotkeys();
  void removeRuleWhileEnabled_keepsHotkeys();
  void replaceRulesWhileEnabled_releasesOldHotkeys();

private:
  Arch m_arch;
  Log m_log;
};

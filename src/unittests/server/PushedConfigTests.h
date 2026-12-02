/*
 * Deskflow -- mouse and keyboard sharing utility
 * SPDX-FileCopyrightText: (C) 2026 Deskflow Developers
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#include <QTest>

class PushedConfigTests : public QObject
{
  Q_OBJECT
private Q_SLOTS:
  void validConfig_accepted();
  void aliasForPrimary_accepted();
  void unparseable_rejected();
  void missingPrimary_rejected();
  void missingProvider_rejected();
};

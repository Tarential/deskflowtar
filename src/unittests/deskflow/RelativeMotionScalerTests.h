/*
 * Deskflow -- mouse and keyboard sharing utility
 * SPDX-FileCopyrightText: (C) 2026 Deskflow Developers
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#include <QTest>

class RelativeMotionScalerTests : public QObject
{
  Q_OBJECT
private Q_SLOTS:
  void defaultMultiplier_isExact();
  void batchesAddUp();
  void takeClearsPending();
  void fractionalScaling_carriesRemainder();
  void fractionalScaling_negativeMotion();
  void fractionalScaling_reversalDoesNotDrift();
  void largeMultiplier();
  void invalidMultiplier_fallsBackToOne();
  void reset_dropsRemainder();
  void hugeMotion_clampedAndCarried();
};

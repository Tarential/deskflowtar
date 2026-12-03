/*
 * Deskflow -- mouse and keyboard sharing utility
 * SPDX-FileCopyrightText: (C) 2026 Deskflow Developers
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#include "RelativeMotionScalerTests.h"

#include "deskflow/RelativeMotionScaler.h"

#include <cmath>
#include <limits>

using deskflow::RelativeMotionScaler;

void RelativeMotionScalerTests::defaultMultiplier_isExact()
{
  RelativeMotionScaler s;
  int32_t dx = 0;
  int32_t dy = 0;
  s.add(3, -7);
  s.take(dx, dy);
  QCOMPARE(dx, 3);
  QCOMPARE(dy, -7);
}

void RelativeMotionScalerTests::batchesAddUp()
{
  // eight 1 kHz-style reports in one batch become one motion event
  RelativeMotionScaler s;
  for (int i = 0; i < 8; ++i) {
    s.add(1, -2);
  }
  QVERIFY(s.hasPending());
  int32_t dx = 0;
  int32_t dy = 0;
  s.take(dx, dy);
  QCOMPARE(dx, 8);
  QCOMPARE(dy, -16);
}

void RelativeMotionScalerTests::takeClearsPending()
{
  RelativeMotionScaler s;
  s.add(5, 5);
  int32_t dx = 0;
  int32_t dy = 0;
  s.take(dx, dy);
  QVERIFY(!s.hasPending());
  s.take(dx, dy);
  QCOMPARE(dx, 0);
  QCOMPARE(dy, 0);
}

void RelativeMotionScalerTests::fractionalScaling_carriesRemainder()
{
  // at 0.5x, single-count reports must still move the cursor every other report
  RelativeMotionScaler s(0.5);
  int64_t totalX = 0;
  int64_t totalY = 0;
  for (int i = 0; i < 1001; ++i) {
    s.add(1, 3);
    int32_t dx = 0;
    int32_t dy = 0;
    s.take(dx, dy);
    QVERIFY(dx == 0 || dx == 1);
    totalX += dx;
    totalY += dy;
  }
  QCOMPARE(totalX, int64_t{500});  // 500.5 -> 500, 0.5 carried
  QCOMPARE(totalY, int64_t{1501}); // 1501.5 -> 1501, 0.5 carried
}

void RelativeMotionScalerTests::fractionalScaling_negativeMotion()
{
  RelativeMotionScaler s(1.5);
  int64_t total = 0;
  for (int i = 0; i < 100; ++i) {
    s.add(-1, 0);
    int32_t dx = 0;
    int32_t dy = 0;
    s.take(dx, dy);
    total += dx;
  }
  QCOMPARE(total, int64_t{-150});
}

void RelativeMotionScalerTests::fractionalScaling_reversalDoesNotDrift()
{
  // moving back and forth by the same raw amount returns to the start (within one pixel)
  RelativeMotionScaler s(0.3);
  int64_t total = 0;
  for (int round = 0; round < 50; ++round) {
    for (int i = 0; i < 7; ++i) {
      s.add(1, 0);
      int32_t dx = 0;
      int32_t dy = 0;
      s.take(dx, dy);
      total += dx;
    }
    for (int i = 0; i < 7; ++i) {
      s.add(-1, 0);
      int32_t dx = 0;
      int32_t dy = 0;
      s.take(dx, dy);
      total += dx;
    }
  }
  QVERIFY(std::llabs(total) <= 1);
}

void RelativeMotionScalerTests::largeMultiplier()
{
  RelativeMotionScaler s(2.0);
  s.add(4, -9);
  int32_t dx = 0;
  int32_t dy = 0;
  s.take(dx, dy);
  QCOMPARE(dx, 8);
  QCOMPARE(dy, -18);
}

void RelativeMotionScalerTests::invalidMultiplier_fallsBackToOne()
{
  RelativeMotionScaler s(0.0);
  QCOMPARE(s.multiplier(), 1.0);
  s.setMultiplier(-2.0);
  QCOMPARE(s.multiplier(), 1.0);
  s.setMultiplier(std::numeric_limits<double>::quiet_NaN());
  QCOMPARE(s.multiplier(), 1.0);
  s.setMultiplier(std::numeric_limits<double>::infinity());
  QCOMPARE(s.multiplier(), 1.0);
  s.setMultiplier(1.25);
  QCOMPARE(s.multiplier(), 1.25);
}

void RelativeMotionScalerTests::reset_dropsRemainder()
{
  RelativeMotionScaler s(0.5);
  int32_t dx = 0;
  int32_t dy = 0;
  s.add(1, 1);
  s.take(dx, dy);
  QCOMPARE(dx, 0);
  s.reset();
  s.add(1, 1);
  s.take(dx, dy);
  QCOMPARE(dx, 0); // the earlier half pixel was dropped
  s.add(1, 1);
  s.take(dx, dy);
  QCOMPARE(dx, 1);
}

void RelativeMotionScalerTests::hugeMotion_clampedAndCarried()
{
  RelativeMotionScaler s(2.0);
  const int64_t big = std::numeric_limits<int32_t>::max();
  s.add(big, 0);
  int32_t dx = 0;
  int32_t dy = 0;
  s.take(dx, dy);
  QCOMPARE(dx, std::numeric_limits<int32_t>::max());
  s.take(dx, dy);
  QCOMPARE(dx, std::numeric_limits<int32_t>::max());
}

QTEST_MAIN(RelativeMotionScalerTests)

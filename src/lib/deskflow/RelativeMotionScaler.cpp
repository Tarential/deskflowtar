/*
 * Deskflow -- mouse and keyboard sharing utility
 * SPDX-FileCopyrightText: (C) 2026 Deskflow Developers
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#include "deskflow/RelativeMotionScaler.h"

#include <cmath>
#include <limits>

namespace deskflow {

RelativeMotionScaler::RelativeMotionScaler(double multiplier)
{
  setMultiplier(multiplier);
}

void RelativeMotionScaler::setMultiplier(double multiplier)
{
  m_multiplier = (std::isfinite(multiplier) && multiplier > 0.0) ? multiplier : 1.0;
  m_remainderX = 0.0;
  m_remainderY = 0.0;
}

void RelativeMotionScaler::add(int64_t dx, int64_t dy)
{
  m_pendingX += dx;
  m_pendingY += dy;
}

void RelativeMotionScaler::take(int32_t &dx, int32_t &dy)
{
  dx = scaleAxis(m_pendingX, m_remainderX);
  dy = scaleAxis(m_pendingY, m_remainderY);
  m_pendingX = 0;
  m_pendingY = 0;
}

void RelativeMotionScaler::reset()
{
  m_pendingX = 0;
  m_pendingY = 0;
  m_remainderX = 0.0;
  m_remainderY = 0.0;
}

int32_t RelativeMotionScaler::scaleAxis(int64_t counts, double &remainder) const
{
  constexpr auto kMax = static_cast<double>(std::numeric_limits<int32_t>::max());
  constexpr auto kMin = static_cast<double>(std::numeric_limits<int32_t>::min());

  // exact for the default multiplier: no floating point involved
  if (m_multiplier == 1.0 && remainder == 0.0 && counts <= INT32_MAX && counts >= INT32_MIN) {
    return static_cast<int32_t>(counts);
  }

  const double wanted = static_cast<double>(counts) * m_multiplier + remainder;
  // truncate toward zero so the carried fraction has the same sign as the motion
  double whole = std::trunc(wanted);
  if (whole > kMax) {
    whole = kMax;
  } else if (whole < kMin) {
    whole = kMin;
  }
  remainder = wanted - whole;
  return static_cast<int32_t>(whole);
}

} // namespace deskflow

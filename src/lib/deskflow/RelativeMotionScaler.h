/*
 * Deskflow -- mouse and keyboard sharing utility
 * SPDX-FileCopyrightText: (C) 2026 Deskflow Developers
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#pragma once

#include <cstdint>

namespace deskflow {

/**
 * @brief Adds up relative mouse counts and scales them to whole pixels.
 *
 * Raw mouse input arrives as many small relative reports (thousands per
 * second on a high polling rate mouse). Reports are added up exactly, then
 * scaled by a pointer speed multiplier. Scaling rarely produces whole pixels,
 * so the leftover fraction is carried into the next call: over any run of
 * calls the total output never drifts more than one pixel per axis from
 * multiplier times the total input. With a multiplier of 1.0 the output is
 * exactly the input.
 */
class RelativeMotionScaler
{
public:
  explicit RelativeMotionScaler(double multiplier = 1.0);

  /// Sets the multiplier; values that aren't positive and finite are treated as 1.0.
  void setMultiplier(double multiplier);
  double multiplier() const
  {
    return m_multiplier;
  }

  /// Adds raw counts to the pending total.
  void add(int64_t dx, int64_t dy);

  /// Whether add() has been called since the last take().
  bool hasPending() const
  {
    return m_pendingX != 0 || m_pendingY != 0;
  }

  /**
   * @brief Scales the pending total and returns it as whole pixels.
   *
   * The pending total is cleared and any fraction is kept for the next call.
   * The result is clamped to the int32 range (any excess is carried, not lost).
   */
  void take(int32_t &dx, int32_t &dy);

  /// Drops the pending total and leftover fractions (e.g. when the cursor changes screens).
  void reset();

private:
  int32_t scaleAxis(int64_t counts, double &remainder) const;

  double m_multiplier = 1.0;
  int64_t m_pendingX = 0;
  int64_t m_pendingY = 0;
  double m_remainderX = 0.0;
  double m_remainderY = 0.0;
};

} // namespace deskflow

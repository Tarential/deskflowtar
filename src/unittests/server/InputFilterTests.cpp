/*
 * Deskflow -- mouse and keyboard sharing utility
 * SPDX-FileCopyrightText: (C) 2026 Deskflow Developers
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#include "InputFilterTests.h"

#include "base/EventQueue.h"
#include "deskflow/IPrimaryScreen.h"
#include "server/InputFilter.h"
#include "server/PrimaryClient.h"
#include "server/Server.h"

#include <map>
#include <vector>

namespace {

//! Like the OS: refuses a key that is already registered
class FakePrimary : public PrimaryClient
{
public:
  FakePrimary() : PrimaryClient("host", nullptr)
  {
  }

  uint32_t registerHotKey(KeyID key, KeyModifierMask) override
  {
    for (const auto &[id, held] : m_held) {
      if (held == key) {
        ++m_clashes;
        return 0;
      }
    }
    m_held[++m_lastId] = key;
    return m_lastId;
  }

  void unregisterHotKey(uint32_t id) override
  {
    m_held.erase(id);
  }

  void *getEventTarget() const override
  {
    return const_cast<FakePrimary *>(this);
  }

  uint32_t idOf(KeyID key) const
  {
    for (const auto &[id, held] : m_held) {
      if (held == key) {
        return id;
      }
    }
    return 0;
  }

  std::map<uint32_t, KeyID> m_held;
  uint32_t m_lastId = 0;
  int m_clashes = 0;
};

InputFilter::Rule makeRule(IEventQueue *events, KeyID key, Direction direction)
{
  InputFilter::Rule rule(
      new InputFilter::KeystrokeCondition(events, key, KeyModifierAlt)
  );
  rule.adoptAction(new InputFilter::SwitchInDirectionAction(events, direction), true);
  return rule;
}

//! Presses a hotkey and returns the directions switched to
std::vector<Direction> press(EventQueue &events, InputFilter &filter, const FakePrimary &primary, KeyID key)
{
  std::vector<Direction> result;
  events.addHandler(EventTypes::ServerSwitchInDirection, &filter, [&result](const Event &e) {
    result.push_back(static_cast<Server::SwitchInDirectionInfo *>(e.getData())->m_direction);
  });
  Event event(
      EventTypes::PrimaryScreenHotkeyDown, primary.getEventTarget(), IPrimaryScreen::HotKeyInfo::alloc(primary.idOf(key))
  );
  events.dispatchEvent(event);
  Event::deleteData(event);
  events.removeHandler(EventTypes::ServerSwitchInDirection, &filter);
  return result;
}

} // namespace

void InputFilterTests::initTestCase()
{
  m_arch.init();
}

void InputFilterTests::addRuleWhileEnabled_keepsHotkeys()
{
  EventQueue events;
  FakePrimary primary;
  InputFilter filter(&events);
  filter.setPrimaryClient(&primary);

  // growing the rule list must not disturb rules that are already enabled
  for (KeyID key = 'a'; key <= 'j'; ++key) {
    filter.addFilterRule(makeRule(&events, key, key == 'a' ? Direction::Left : Direction::Right));
  }

  QCOMPARE(press(events, filter, primary, 'a'), std::vector{Direction::Left});
  QCOMPARE(press(events, filter, primary, 'b'), std::vector{Direction::Right});

  filter.setPrimaryClient(nullptr);
  QVERIFY(primary.m_held.empty());
}

void InputFilterTests::removeRuleWhileEnabled_keepsHotkeys()
{
  EventQueue events;
  FakePrimary primary;
  InputFilter filter(&events);
  filter.setPrimaryClient(&primary);
  filter.addFilterRule(makeRule(&events, 'x', Direction::Left));
  filter.addFilterRule(makeRule(&events, 'h', Direction::Left));
  filter.addFilterRule(makeRule(&events, 'l', Direction::Right));

  filter.removeFilterRule(0);

  QCOMPARE(press(events, filter, primary, 'h'), std::vector{Direction::Left});
  QCOMPARE(press(events, filter, primary, 'l'), std::vector{Direction::Right});
}

void InputFilterTests::replaceRulesWhileEnabled_releasesOldHotkeys()
{
  EventQueue events;
  FakePrimary primary;
  InputFilter pushed(&events);
  pushed.addFilterRule(makeRule(&events, 'l', Direction::Right));
  pushed.addFilterRule(makeRule(&events, 'h', Direction::Left));

  InputFilter live(&events);
  live.setPrimaryClient(&primary);

  // what a server does each time a client pushes the layout
  for (int i = 0; i < 3; ++i) {
    live = pushed;
    live.addFilterRule(makeRule(&events, 's', Direction::Top));

    QCOMPARE(primary.m_clashes, 0);
    QCOMPARE(press(events, live, primary, 'h'), std::vector{Direction::Left});
    QCOMPARE(press(events, live, primary, 'l'), std::vector{Direction::Right});
  }
}

QTEST_MAIN(InputFilterTests)

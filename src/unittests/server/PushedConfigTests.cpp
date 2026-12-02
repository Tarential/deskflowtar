/*
 * Deskflow -- mouse and keyboard sharing utility
 * SPDX-FileCopyrightText: (C) 2026 Deskflow Developers
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#include "PushedConfigTests.h"

#include "server/Config.h"
#include "server/PushedConfig.h"

using namespace deskflow::server;

namespace {

const std::string kLayout = R"(section: screens
	host:
	tvcomp:
	laptop:
end
section: aliases
	host:
		host-windows
end
section: links
	host:
		right = tvcomp
	tvcomp:
		left = host
		right = laptop
	laptop:
		left = tvcomp
end
)";

} // namespace

void PushedConfigTests::validConfig_accepted()
{
  Config out(nullptr);

  const auto error = parsePushedConfig(kLayout, "host", "tvcomp", out);

  QVERIFY2(!error.has_value(), error.value_or("").c_str());
  QVERIFY(out.isScreen("laptop"));
  QCOMPARE(out.getNeighbor("host", Direction::Right, 0.5f, nullptr), "tvcomp");
}

void PushedConfigTests::aliasForPrimary_accepted()
{
  Config out(nullptr);

  const auto error = parsePushedConfig(kLayout, "host-windows", "tvcomp", out);

  QVERIFY2(!error.has_value(), error.value_or("").c_str());
}

void PushedConfigTests::unparseable_rejected()
{
  Config out(nullptr);
  QVERIFY(out.addScreen("untouched"));

  const auto error = parsePushedConfig("section: nonsense\n", "host", "tvcomp", out);

  QVERIFY(error.has_value());
  QVERIFY(out.isScreen("untouched"));
}

void PushedConfigTests::missingPrimary_rejected()
{
  Config out(nullptr);
  QVERIFY(out.addScreen("untouched"));

  const auto error = parsePushedConfig(kLayout, "someoneelse", "tvcomp", out);

  QVERIFY(error.has_value());
  QVERIFY(error->find("someoneelse") != std::string::npos);
  QVERIFY(out.isScreen("untouched"));
}

void PushedConfigTests::missingProvider_rejected()
{
  Config out(nullptr);

  const auto error = parsePushedConfig(kLayout, "host", "phone", out);

  QVERIFY(error.has_value());
  QVERIFY(error->find("phone") != std::string::npos);
}

QTEST_MAIN(PushedConfigTests)

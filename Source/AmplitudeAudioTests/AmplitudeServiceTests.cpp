// Copyright (c) 2026-present Sparky Studios. All rights reserved.
//
// Licensed under the Apache License, Version 2.0 (the "License");
// you may not use this file except in compliance with the License.
// You may obtain a copy of the License at
//
//     `http://www.apache.org/licenses/LICENSE-2.0`
//
// Unless required by applicable law or agreed to in writing, software
// distributed under the License is distributed on an "AS IS" BASIS,
// WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
// See the License for the specific language governing permissions and
// limitations under the License.

#include "TestFixture.h"
#include "TestStaticPlugin.h"

#include <ThirdParty/catch2/catch.hpp>

#include <SparkyStudios/Audio/Amplitude/Amplitude.h>

using AmplitudeAudio::AmplitudeService;
using AmplitudeAudioTests::MakeProfile;
using AmplitudeAudioTests::ServiceGuard;

TEST_CASE("service starts with a valid profile and stops cleanly", "[service]")
{
    String root, buildPath;
    REQUIRE_TEST_PROJECT(root, buildPath);
    ServiceGuard guard;
    AmplitudeService& service = AmplitudeService::Get();

    REQUIRE(service.Startup(MakeProfile(TEXT("pc.config.amconfig"), {TEXT("init.ambank")}), root, buildPath));
    CHECK(service.IsRunning());
    CHECK_FALSE(service.IsUsingPackage());
    CHECK(service.IsSoundBankLoaded(TEXT("init.ambank")));

    service.Shutdown();
    CHECK_FALSE(service.IsRunning());
    CHECK_FALSE(service.IsSoundBankLoaded(TEXT("init.ambank")));
}

TEST_CASE("service restarts after a shutdown", "[service]")
{
    String root, buildPath;
    REQUIRE_TEST_PROJECT(root, buildPath);
    ServiceGuard guard;
    AmplitudeService& service = AmplitudeService::Get();

    REQUIRE(service.Startup(MakeProfile(TEXT("pc.config.amconfig")), root, buildPath));
    service.Shutdown();
    CHECK(service.Startup(MakeProfile(TEXT("pc.config.amconfig")), root, buildPath));
}

TEST_CASE("startup fails without an engine config file", "[service]")
{
    String root, buildPath;
    REQUIRE_TEST_PROJECT(root, buildPath);
    ServiceGuard guard;

    CHECK_FALSE(AmplitudeService::Get().Startup(MakeProfile(TEXT("")), root, buildPath));
    CHECK_FALSE(AmplitudeService::Get().IsRunning());
}

TEST_CASE("startup fails with a missing engine config and leaves a clean state", "[service]")
{
    String root, buildPath;
    REQUIRE_TEST_PROJECT(root, buildPath);
    ServiceGuard guard;
    AmplitudeService& service = AmplitudeService::Get();

    CHECK_FALSE(service.Startup(MakeProfile(TEXT("missing.amconfig")), root, buildPath));
    CHECK_FALSE(service.IsRunning());

    CHECK(service.Startup(MakeProfile(TEXT("pc.config.amconfig")), root, buildPath));
}

TEST_CASE("startup fails with a missing init bank", "[service]")
{
    String root, buildPath;
    REQUIRE_TEST_PROJECT(root, buildPath);
    ServiceGuard guard;

    CHECK_FALSE(AmplitudeService::Get().Startup(MakeProfile(TEXT("pc.config.amconfig"), {TEXT("missing.ambank")}), root, buildPath));
    CHECK_FALSE(AmplitudeService::Get().IsRunning());
}

TEST_CASE("sound banks are reference counted", "[service]")
{
    String root, buildPath;
    REQUIRE_TEST_PROJECT(root, buildPath);
    ServiceGuard guard;
    AmplitudeService& service = AmplitudeService::Get();
    REQUIRE(service.Startup(MakeProfile(TEXT("pc.config.amconfig")), root, buildPath));

    REQUIRE(service.LoadSoundBank(TEXT("sample_01.ambank"), true));
    REQUIRE(service.LoadSoundBank(TEXT("sample_01.ambank"), true));
    CHECK(service.IsSoundBankLoaded(TEXT("sample_01.ambank")));

    service.UnloadSoundBank(TEXT("sample_01.ambank"));
    CHECK(service.IsSoundBankLoaded(TEXT("sample_01.ambank")));

    service.UnloadSoundBank(TEXT("sample_01.ambank"));
    CHECK_FALSE(service.IsSoundBankLoaded(TEXT("sample_01.ambank")));
}

TEST_CASE("loading a missing sound bank fails", "[service]")
{
    String root, buildPath;
    REQUIRE_TEST_PROJECT(root, buildPath);
    ServiceGuard guard;
    REQUIRE(AmplitudeService::Get().Startup(MakeProfile(TEXT("pc.config.amconfig")), root, buildPath));

    CHECK_FALSE(AmplitudeService::Get().LoadSoundBank(TEXT("missing.ambank"), true));
}

TEST_CASE("async sound bank load completes on later ticks", "[service]")
{
    String root, buildPath;
    REQUIRE_TEST_PROJECT(root, buildPath);
    ServiceGuard guard;
    AmplitudeService& service = AmplitudeService::Get();
    REQUIRE(service.Startup(MakeProfile(TEXT("pc.config.amconfig")), root, buildPath));

    REQUIRE(service.LoadSoundBank(TEXT("sample_01.ambank"), false));
    for (int32 frame = 0; frame < 10000 && !service.IsSoundBankLoaded(TEXT("sample_01.ambank")); ++frame)
    {
        service.Tick();
        Platform::Sleep(1);
    }

    CHECK(service.IsSoundBankLoaded(TEXT("sample_01.ambank")));
}

TEST_CASE("bank calls are ignored while the engine is stopped", "[service]")
{
    AmplitudeService& service = AmplitudeService::Get();
    REQUIRE_FALSE(service.IsRunning());

    CHECK_FALSE(service.LoadSoundBank(TEXT("init.ambank"), true));
    service.UnloadSoundBank(TEXT("init.ambank"));
    CHECK_FALSE(service.IsSoundBankLoaded(TEXT("init.ambank")));
}

TEST_CASE("service reads from a package next to the build path", "[service][package]")
{
    String packageRoot;
    if (!AmplitudeAudioTests::GetTestPackageRoot(packageRoot))
        FAIL("AMPLITUDE_TEST_PACKAGE_ROOT is not set; run the tests through Tests/run-native-tests.ps1.");

    ServiceGuard guard;
    AmplitudeService& service = AmplitudeService::Get();

    REQUIRE(service.Startup(MakeProfile(TEXT("pc.config.amconfig"), {TEXT("init.ambank")}), packageRoot, TEXT("am_build")));
    CHECK(service.IsUsingPackage());
    CHECK(service.IsSoundBankLoaded(TEXT("init.ambank")));
}

TEST_CASE("static plugins are registered at startup", "[service]")
{
    String root, buildPath;
    REQUIRE_TEST_PROJECT(root, buildPath);
    ServiceGuard guard;
    AmplitudeService& service = AmplitudeService::Get();

    REQUIRE(service.Startup(MakeProfile(TEXT("pc.config.amconfig"), {TEXT("init.ambank")}), root, buildPath));
    CHECK(SparkyStudios::Audio::Amplitude::Engine::IsPluginRegistered(AmplitudeAudioTests::TestStaticPlugin::kName));
}

TEST_CASE("plugins are registered again after a restart", "[service]")
{
    namespace Plugin = AmplitudeAudioTests::TestStaticPlugin;

    String root, buildPath;
    REQUIRE_TEST_PROJECT(root, buildPath);
    ServiceGuard guard;
    AmplitudeService& service = AmplitudeService::Get();
    const int registerBefore = Plugin::RegisterCalls;
    const int unregisterBefore = Plugin::UnregisterCalls;

    REQUIRE(service.Startup(MakeProfile(TEXT("pc.config.amconfig"), {TEXT("init.ambank")}), root, buildPath));
    service.Shutdown();
    REQUIRE(service.Startup(MakeProfile(TEXT("pc.config.amconfig"), {TEXT("init.ambank")}), root, buildPath));

    CHECK(SparkyStudios::Audio::Amplitude::Engine::IsPluginRegistered(Plugin::kName));
    CHECK(Plugin::RegisterCalls - registerBefore == 2);
    CHECK(Plugin::UnregisterCalls - unregisterBefore == 1);
}

TEST_CASE("a profile plugin is loaded again after a restart", "[service]")
{
    using SparkyStudios::Audio::Amplitude::Engine;

    String root, buildPath, sdk;
    REQUIRE_TEST_PROJECT(root, buildPath);
    if (Platform::GetEnvironmentVariable(TEXT("AM_SDK_PATH"), sdk) || sdk.IsEmpty())
        FAIL("Set AM_SDK_PATH to the Amplitude SDK installation holding lib/libtest_plugin (see README, Running Tests).");

    // The SDK's test plugin lives outside the project, so its folder is searched for the whole test, not through the profile.
    const StringAnsi sdkLibAnsi = (sdk / TEXT("lib")).ToStringAnsi();
    const SparkyStudios::Audio::Amplitude::AmOsString sdkLib = AM_STRING_TO_OS_STRING(sdkLibAnsi.Get());
    Engine::AddPluginSearchPath(sdkLib);
    struct SearchPathGuard
    {
        SparkyStudios::Audio::Amplitude::AmOsString Path;
        ~SearchPathGuard() { Engine::RemovePluginSearchPath(Path); }
    } searchPathGuard{sdkLib};

    ServiceGuard guard;
    AmplitudeService& service = AmplitudeService::Get();
    AmplitudePlatformProfile profile = MakeProfile(TEXT("pc.config.amconfig"), {TEXT("init.ambank")});
    AmplitudePlugin plugin;
    plugin.Name = TEXT("test_plugin");
    profile.Plugins.Add(plugin);

    REQUIRE(service.Startup(profile, root, buildPath));
    REQUIRE(Engine::IsPluginRegistered("Test Plugin"));
    service.Shutdown();
    CHECK_FALSE(Engine::IsPluginRegistered("Test Plugin"));

    REQUIRE(service.Startup(profile, root, buildPath));
    CHECK(Engine::IsPluginRegistered("Test Plugin"));
}

TEST_CASE("a static plugin wins over a profile plugin of the same name", "[service]")
{
    using SparkyStudios::Audio::Amplitude::Engine;
    namespace Plugin = AmplitudeAudioTests::TestStaticPlugin;

    String root, buildPath, sdk;
    REQUIRE_TEST_PROJECT(root, buildPath);
    if (Platform::GetEnvironmentVariable(TEXT("AM_SDK_PATH"), sdk) || sdk.IsEmpty())
        FAIL("Set AM_SDK_PATH to the Amplitude SDK installation holding lib/libtest_plugin_no_hooks (see README, Running Tests).");

    const StringAnsi sdkLibAnsi = (sdk / TEXT("lib")).ToStringAnsi();
    const SparkyStudios::Audio::Amplitude::AmOsString sdkLib = AM_STRING_TO_OS_STRING(sdkLibAnsi.Get());
    Engine::AddPluginSearchPath(sdkLib);
    struct SearchPathGuard
    {
        SparkyStudios::Audio::Amplitude::AmOsString Path;
        ~SearchPathGuard() { Engine::RemovePluginSearchPath(Path); }
    } searchPathGuard{sdkLib};

    ServiceGuard guard;
    AmplitudeService& service = AmplitudeService::Get();
    AmplitudePlatformProfile profile = MakeProfile(TEXT("pc.config.amconfig"), {TEXT("init.ambank")});
    AmplitudePlugin plugin;
    plugin.Name = TEXT("test_plugin_no_hooks");
    profile.Plugins.Add(plugin);
    const int registerBefore = Plugin::DuplicateRegisterCalls;

    REQUIRE(service.Startup(profile, root, buildPath));
    CHECK(Engine::IsPluginRegistered(Plugin::kDuplicateName));
    CHECK(Plugin::DuplicateRegisterCalls - registerBefore == 1);
}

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

#include "TestStaticPlugin.h"

// Before any SDK header: the SDK uses C++20, this module builds as C++17.
#include <AmplitudeAudio/Core/Cpp20Compat.h>

#include <SparkyStudios/Audio/Amplitude/Amplitude.h>

using namespace SparkyStudios::Audio::Amplitude;

namespace AmplitudeAudioTests::TestStaticPlugin
{
    int RegisterCalls = 0;
    int UnregisterCalls = 0;
    int DuplicateRegisterCalls = 0;

    namespace
    {
        bool Register(const PluginHost*)
        {
            ++RegisterCalls;
            return true;
        }

        bool Unregister(const PluginHost*)
        {
            ++UnregisterCalls;
            return true;
        }

        bool RegisterDuplicate(const PluginHost*)
        {
            ++DuplicateRegisterCalls;
            return true;
        }

        bool UnregisterDuplicate(const PluginHost*)
        {
            return true;
        }
    } // namespace

    const PluginDescriptor kDescriptor = {
        .abiVersion = AM_PLUGIN_ABI_VERSION,
        .structSize = sizeof(PluginDescriptor),
        .name = kName,
        .version = "1.0.0",
        .description = "A plugin linked statically into the test module.",
        .author = "Sparky Studios",
        .copyright = "Copyright (c) 2026-present Sparky Studios. All rights reserved.",
        .license = "Apache License, Version 2.0",
        .Register = Register,
        .Unregister = Unregister,
        .GetInterface = nullptr,
    };

    const PluginDescriptor kDuplicateDescriptor = {
        .abiVersion = AM_PLUGIN_ABI_VERSION,
        .structSize = sizeof(PluginDescriptor),
        .name = kDuplicateName,
        .version = "1.0.0",
        .description = "A static plugin sharing its name with a plugin library.",
        .author = "Sparky Studios",
        .copyright = "Copyright (c) 2026-present Sparky Studios. All rights reserved.",
        .license = "Apache License, Version 2.0",
        .Register = RegisterDuplicate,
        .Unregister = UnregisterDuplicate,
        .GetInterface = nullptr,
    };
} // namespace AmplitudeAudioTests::TestStaticPlugin

AM_DEFINE_STATIC_PLUGIN(FlaxTestStaticPlugin, AmplitudeAudioTests::TestStaticPlugin::kDescriptor)
AM_STATIC_LINK_PLUGIN(FlaxTestStaticPlugin)

AM_DEFINE_STATIC_PLUGIN(FlaxTestDuplicatePlugin, AmplitudeAudioTests::TestStaticPlugin::kDuplicateDescriptor)
AM_STATIC_LINK_PLUGIN(FlaxTestDuplicatePlugin)

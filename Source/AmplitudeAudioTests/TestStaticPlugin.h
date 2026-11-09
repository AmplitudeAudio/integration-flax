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

#pragma once

namespace AmplitudeAudioTests::TestStaticPlugin
{
    /// <summary>The name the test static plugin registers under.</summary>
    inline constexpr const char* kName = "Flax Test Static Plugin";

    /// <summary>How many times the SDK called the plugin's Register and Unregister. They only grow: tests compare deltas.</summary>
    extern int RegisterCalls;
    extern int UnregisterCalls;

    /// <summary>
    /// A second static plugin, named like the SDK's test_plugin_no_hooks library, to check which copy wins when a game links a
    /// plugin statically and still lists its library in the profile.
    /// </summary>
    inline constexpr const char* kDuplicateName = "Test Plugin Without Frame Callbacks";
    extern int DuplicateRegisterCalls;
} // namespace AmplitudeAudioTests::TestStaticPlugin

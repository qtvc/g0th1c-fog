#include "ll/api/input/KeyRegistry.h"
#include "ll/api/memory/Hook.h"
#include "ll/api/mod/NativeMod.h"
#include "ll/api/mod/RegisterHelper.h"
#include "mc/client/renderer/game/LevelRendererPlayer.h"
#include "mc/client/world/level/fog/FogDistanceSetting.h"

#include <atomic>

namespace g0th1c_fog {

std::atomic<bool> fogHidden{true};

// Vanilla resolves distance fog from the view distance every frame. This runs
// right after that, and pushes the fog range past the render distance so the
// world is drawn without the grey wall. Turning it off restores nothing: the
// next frame writes vanilla values again.
LL_TYPE_INSTANCE_HOOK(
    SetupFogHook,
    ll::memory::HookPriority::Normal,
    LevelRendererPlayer,
    &LevelRendererPlayer::$setupFog,
    void,
    ::ScreenContext& screenContext,
    float skyIntensityOverride
) {
    origin(screenContext, skyIntensityOverride);
    if (!fogHidden.load(std::memory_order_relaxed)) return;
    auto& fog = *mCurrentDistanceFog;
    fog.mStart = 512.f;
    fog.mEnd = 640.f;
}

class FogMod {
public:
    static FogMod& getInstance() {
        static FogMod instance;
        return instance;
    }

    FogMod() : mSelf(*ll::mod::NativeMod::current()) {}

    [[nodiscard]] ll::mod::NativeMod& getSelf() const { return mSelf; }

    bool load() {
        getSelf().getLogger().info("G0th1c No Fog loading");
        return true;
    }

    bool enable() {
        SetupFogHook::hook();
        try {
            auto& key = ll::input::KeyRegistry::getInstance().getOrCreateKey("g0th1c_fog_toggle", {0x76}); // 0x76 is F7
            key.registerButtonDownHandler([](::FocusImpact, ::IClientInstance&) {
                bool next = !fogHidden.load(std::memory_order_relaxed);
                fogHidden.store(next, std::memory_order_relaxed);
                FogMod::getInstance().getSelf().getLogger().info("fog removed: {}", next);
            });
        } catch (...) {
            getSelf().getLogger().warn("could not register the F7 key, fog stays removed");
        }
        getSelf().getLogger().info("G0th1c No Fog enabled, fog removed: {}", fogHidden.load());
        return true;
    }

    bool disable() {
        SetupFogHook::unhook();
        return true;
    }

private:
    ll::mod::NativeMod& mSelf;
};

} // namespace g0th1c_fog

LL_REGISTER_MOD(g0th1c_fog::FogMod, g0th1c_fog::FogMod::getInstance());

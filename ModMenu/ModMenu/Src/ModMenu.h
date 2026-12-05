#pragma once

#include "IPluginInterface.h"

#include <Glacier/ZEntity.h>
#include <Glacier/ZInput.h>

class ZHM5CrippleBox;

class ModMenu : public IPluginInterface {
public:
    ModMenu();
    ~ModMenu() override;

    void Init() override;
    void OnEngineInitialized() override;
    void OnDrawMenu() override;
    void OnDrawUI(bool p_HasFocus) override;

private:
    void OnFrameUpdate(const SGameUpdateEvent& p_UpdateEvent);

    bool CreateCrippleBox(ZEntityRef& p_Entity);
    void DeleteCrippleBox(ZEntityRef& p_Entity);
    void SetInfiniteAmmo(bool p_Enabled);
    void SetNoclip(bool p_Enabled);

    DECLARE_PLUGIN_DETOUR(ModMenu, void, OnClearScene, ZEntitySceneContext* th, bool p_FullyUnloadScene);

    DECLARE_PLUGIN_DETOUR(
        ModMenu,
        void,
        ZSecuritySystemCameraManager_OnFrameUpdate,
        ZSecuritySystemCameraManager* th,
        const SGameUpdateEvent& updateEvent
    );
    DECLARE_PLUGIN_DETOUR(
        ModMenu,
        void,
        ZSecuritySystemCamera_FrameUpdate,
        ZSecuritySystemCamera* th,
        const SGameUpdateEvent& updateEvent
    );

    DECLARE_PLUGIN_DETOUR(ModMenu, void, ZHM5ItemWeapon_SetBulletsInMagazine, IFirearm* th, int32_t nBullets);

    DECLARE_PLUGIN_DETOUR(
        ModMenu,
        void,
        ZHitmanMorphemePostProcessor_UpdateWeaponRecoil,
        ZHitmanMorphemePostProcessor* th,
        float fDeltaTime,
        const THashMap<int32_t, int32_t, TDefaultHashMapPolicy<int32_t>>& charboneMap,
        TArrayRef<int32_t> hierarchy
    );

    DECLARE_PLUGIN_DETOUR(
        ModMenu,
        void,
        ZHM5WeaponRecoilController_RecoilWeapon,
        ZHM5WeaponRecoilController* th,
        const TEntityRef<ZHM5ItemWeapon>& rWeapon
    );

    DECLARE_PLUGIN_DETOUR(ModMenu, bool, ZHM5ItemWeapon_FireProjectiles, ZHM5ItemWeapon* th, bool bMayStartSound);

    DECLARE_PLUGIN_DETOUR(ModMenu, bool, ZHM5ItemWeapon_IsFiring, IFirearm* th);

    DECLARE_PLUGIN_DETOUR(ModMenu, bool, ZActor_YouGotHit, IBaseCharacter* th, const SHitInfo& hitInfo);

    bool m_ShowWindow = false;
    bool m_IsInfiniteAmmoEnabled = false;
    bool m_IsNoReloadEnabled = false;
    bool m_IsNoRecoilEnabled = false;
    bool m_IsSuperAccuracyEnabled = false;
    bool m_IsRapidFireEnabled = false;
    bool m_IsOneHitKillEnabled = false;
    bool m_IsNoclipEnabled = false;
    bool m_HasSavedPosition = false;

    float m_GameSpeed = 1.f;
    float m_NoclipSpeed = 5.f;

    SMatrix m_NoclipPosition = {};
    SMatrix m_SavedPosition = {};

    ZEntityRef m_AmmoBox;
    ZEntityRef m_NoclipBox;

    ZInputAction m_ToggleNoclipAction;
    ZInputAction m_ForwardAction;
    ZInputAction m_BackwardAction;
    ZInputAction m_LeftAction;
    ZInputAction m_RightAction;
    ZInputAction m_FastAction;
};

DECLARE_ZHM_PLUGIN(ModMenu)

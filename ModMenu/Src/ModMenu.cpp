#include "ModMenu.h"

#include <IconsMaterialDesign.h>

#include <Glacier/ZContentKitManager.h>
#include <Glacier/ZActor.h>
#include <Glacier/ZSpatialEntity.h>
#include <Glacier/ZAction.h>
#include <Glacier/ZHM5CrippleBox.h>
#include <Glacier/ZModule.h>
#include <Glacier/ZItem.h>
#include <Glacier/ZHitman5.h>
#include <Glacier/ZCameraEntity.h>
#include <Glacier/ZGeomEntity.h>
#include <Glacier/ZKnowledge.h>
#include <Glacier/ZGameLoopManager.h>
#include <Glacier/ZGameTime.h>
#include <Glacier/ZInputActionManager.h>
#include <Glacier/SGameUpdateEvent.h>
#include <Glacier/SExternalReferences.h>

#include "Hooks.h"
#include "Logging.h"

#undef min

ModMenu::ModMenu() :
    m_ToggleNoclipAction("ToggleNoclip"),
    m_ForwardAction("Forward"),
    m_BackwardAction("Backward"),
    m_LeftAction("Left"),
    m_RightAction("Right"),
    m_FastAction("Fast")
{
}

ModMenu::~ModMenu() {
    const ZMemberDelegate<ModMenu, void(const SGameUpdateEvent&)> s_Delegate(this, &ModMenu::OnFrameUpdate);
    Globals::GameLoopManager->UnregisterFrameUpdate(s_Delegate, 1, EUpdateMode::eUpdatePlayMode);

    if (m_GameSpeed != 1.f) {
        Globals::GameTimeManager->m_fGameTimeMultiplier = 1.f;
    }
}

void ModMenu::Init() {
    Hooks::ZEntitySceneContext_ClearScene->AddDetour(this, &ModMenu::OnClearScene);
    Hooks::ZSecuritySystemCameraManager_OnFrameUpdate->AddDetour(
        this,
        &ModMenu::ZSecuritySystemCameraManager_OnFrameUpdate
    );
    Hooks::ZSecuritySystemCamera_FrameUpdate->AddDetour(this, &ModMenu::ZSecuritySystemCamera_FrameUpdate);

    Hooks::ZHM5ItemWeapon_SetBulletsInMagazine->AddDetour(this, &ModMenu::ZHM5ItemWeapon_SetBulletsInMagazine);
    Hooks::ZHitmanMorphemePostProcessor_UpdateWeaponRecoil->AddDetour(
        this,
        &ModMenu::ZHitmanMorphemePostProcessor_UpdateWeaponRecoil
    );
    Hooks::ZHM5WeaponRecoilController_RecoilWeapon->AddDetour(this, &ModMenu::ZHM5WeaponRecoilController_RecoilWeapon);
    Hooks::ZHM5ItemWeapon_FireProjectiles->AddDetour(this, &ModMenu::ZHM5ItemWeapon_FireProjectiles);
    Hooks::ZHM5ItemWeapon_IsFiring->AddDetour(this, &ModMenu::ZHM5ItemWeapon_IsFiring);
    Hooks::ZActor_YouGotHit->AddDetour(this, &ModMenu::ZActor_YouGotHit);
}

void ModMenu::OnEngineInitialized() {
    const ZMemberDelegate<ModMenu, void(const SGameUpdateEvent&)> s_Delegate(this, &ModMenu::OnFrameUpdate);
    Globals::GameLoopManager->RegisterFrameUpdate(s_Delegate, 1, EUpdateMode::eUpdatePlayMode);

    const char* s_Binds = "NoclipInput={"
        "ToggleNoclip=& | hold(kb,lctrl) hold(kb,rctrl) tap(kb,n);"
        "Forward=hold(kb,w);"
        "Backward=hold(kb,s);"
        "Left=hold(kb,a);"
        "Right=hold(kb,d);"
        "Fast=| hold(kb,lshift) hold(kb,rshift);};";

    if (!ZInputActionManager::AddBindings(s_Binds)) {
        Logger::Debug("[ModMenu] Failed to add bindings.");
    }
}

void ModMenu::OnDrawMenu() {
    if (ImGui::Button(ICON_MD_MAN " MOD MENU")) {
        m_ShowWindow = !m_ShowWindow;
    }
}

void ModMenu::OnDrawUI(const bool p_HasFocus) {
    if (!p_HasFocus || !m_ShowWindow) {
        return;
    }

    ImGui::PushFont(SDK()->GetImGuiBlackFont());
    const auto s_IsExpanded = ImGui::Begin("Mod Menu", &m_ShowWindow);
    ImGui::PushFont(SDK()->GetImGuiRegularFont());

    if (s_IsExpanded) {
        auto s_LocalHitman = SDK()->GetLocalPlayer();
        ZHitman5* s_Hitman = s_LocalHitman.m_pInterfaceRef;
        ZSpatialEntity* s_Spatial = s_Hitman
            ? s_LocalHitman.m_entityRef.QueryInterface<ZSpatialEntity>()
            : nullptr;

        if (!s_Spatial) {
            ImGui::Text("Load a mission first.");
        }

        ImGui::BeginDisabled(!s_Spatial);

        if (s_Spatial) {
            ImGui::SeparatorText("Player");

            if (ZHM5Health* s_Health = s_Hitman->m_pHealth) {
                bool s_IsInvincible = s_Health->m_bInvincible.Get();

                if (ImGui::Checkbox("God mode", &s_IsInvincible)) {
                    s_Health->m_bInvincible.Set(s_IsInvincible);
                }
            }

            bool s_IsInvisible = s_Hitman->m_bIsHiding;

            if (ImGui::Checkbox("Invisible", &s_IsInvisible)) {
                s_Hitman->m_bIsHiding = s_IsInvisible;
            }

            bool s_IsNoclip = m_IsNoclipEnabled;

            if (ImGui::Checkbox("Noclip (Ctrl+N)", &s_IsNoclip)) {
                SetNoclip(s_IsNoclip);
            }

            ImGui::SliderFloat("Noclip speed", &m_NoclipSpeed, 1.f, 50.f);

            ImGui::SeparatorText("Weapons");

            bool s_IsInfiniteAmmo = m_IsInfiniteAmmoEnabled;

            if (ImGui::Checkbox("Infinite ammo", &s_IsInfiniteAmmo)) {
                SetInfiniteAmmo(s_IsInfiniteAmmo);
            }

            ImGui::Checkbox("No reload", &m_IsNoReloadEnabled);
            ImGui::Checkbox("No recoil", &m_IsNoRecoilEnabled);
            ImGui::Checkbox("Super accuracy", &m_IsSuperAccuracyEnabled);
            ImGui::Checkbox("Rapid fire", &m_IsRapidFireEnabled);
            ImGui::Checkbox("One hit kill", &m_IsOneHitKillEnabled);

            ImGui::SeparatorText("World");

            if (ImGui::SliderFloat("Game speed", &m_GameSpeed, 0.05f, 5.f)) {
                Globals::GameTimeManager->m_fGameTimeMultiplier = m_GameSpeed;
            }

            if (ImGui::Button("Reset speed")) {
                m_GameSpeed = 1.f;
                Globals::GameTimeManager->m_fGameTimeMultiplier = 1.f;
            }

            ImGui::SeparatorText("Teleport");

            if (ImGui::Button("Save position")) {
                m_SavedPosition = s_Spatial->GetObjectToWorldMatrix();
                m_HasSavedPosition = true;
            }

            ImGui::SameLine();
            ImGui::BeginDisabled(!m_HasSavedPosition);

            if (ImGui::Button("Go to saved position")) {
                s_Spatial->SetObjectToWorldMatrixFromEditor(m_SavedPosition);
                m_NoclipPosition = m_SavedPosition;
            }

            ImGui::EndDisabled();

            if (ImGui::Button("All items to me")) {
                const ZHM5ActionManager* s_ActionManager = Globals::HM5ActionManager;

                for (size_t i = 0; i < s_ActionManager->m_Actions.size(); ++i) {
                    const ZHM5Action* s_Action = s_ActionManager->m_Actions[i];

                    if (!s_Action || s_Action->m_eActionType != EActionType::AT_PICKUP) {
                        continue;
                    }

                    const ZHM5Item* s_Item = s_Action->m_Object.QueryInterface<ZHM5Item>();

                    if (!s_Item || !s_Item->m_rGeomentity.m_pInterfaceRef) {
                        continue;
                    }

                    s_Item->m_rGeomentity.m_pInterfaceRef->SetObjectToWorldMatrixFromEditor(
                        s_Spatial->GetObjectToWorldMatrix()
                    );
                }
            }

            if (ImGui::Button("All NPCs to me")) {
                for (size_t i = 0; i < *Globals::NextActorId; ++i) {
                    ZActor* s_Actor = Globals::ActorManager->m_activatedActors[i].m_pInterfaceRef;

                    if (!s_Actor) {
                        continue;
                    }

                    ZEntityRef s_Ref;
                    s_Actor->GetID(s_Ref);

                    if (auto s_ActorSpatial = s_Ref.QueryInterface<ZSpatialEntity>()) {
                        s_ActorSpatial->SetObjectToWorldMatrixFromEditor(s_Spatial->GetObjectToWorldMatrix());
                    }
                }
            }
        }

        ImGui::EndDisabled();
    }

    ImGui::PopFont();
    ImGui::End();
    ImGui::PopFont();
}

void ModMenu::OnFrameUpdate(const SGameUpdateEvent& p_UpdateEvent) {
    if (m_GameSpeed != 1.f) {
        Globals::GameTimeManager->m_fGameTimeMultiplier = m_GameSpeed;
    }

    auto s_LocalHitman = SDK()->GetLocalPlayer();

    if (!s_LocalHitman) {
        return;
    }

    if (Functions::ZInputAction_Digital->Call(&m_ToggleNoclipAction, -1)) {
        SetNoclip(!m_IsNoclipEnabled);
    }

    if (!m_IsNoclipEnabled) {
        return;
    }

    const auto s_Spatial = s_LocalHitman.m_entityRef.QueryInterface<ZSpatialEntity>();
    const auto s_Camera = Functions::GetCurrentCamera->Call();

    if (!s_Spatial || !s_Camera) {
        return;
    }

    auto s_CameraTrans = s_Camera->GetObjectToWorldMatrix();

    float s_Speed = m_NoclipSpeed;

    if (Functions::ZInputAction_Digital->Call(&m_FastAction, -1)) {
        s_Speed *= 4.f;
    }

    if (Functions::ZInputAction_Digital->Call(&m_ForwardAction, -1))
        m_NoclipPosition.Trans += s_CameraTrans.Up * -s_Speed * p_UpdateEvent.m_GameTimeDelta.ToSeconds();

    if (Functions::ZInputAction_Digital->Call(&m_BackwardAction, -1))
        m_NoclipPosition.Trans += s_CameraTrans.Up * s_Speed * p_UpdateEvent.m_GameTimeDelta.ToSeconds();

    if (Functions::ZInputAction_Digital->Call(&m_LeftAction, -1))
        m_NoclipPosition.Trans += s_CameraTrans.Right * -s_Speed * p_UpdateEvent.m_GameTimeDelta.ToSeconds();

    if (Functions::ZInputAction_Digital->Call(&m_RightAction, -1))
        m_NoclipPosition.Trans += s_CameraTrans.Right * s_Speed * p_UpdateEvent.m_GameTimeDelta.ToSeconds();

    s_Spatial->SetObjectToWorldMatrixFromEditor(m_NoclipPosition);
}

bool ModMenu::CreateCrippleBox(ZEntityRef& p_Entity) {
    const auto s_Scene = Globals::Hitman5Module->m_pEntitySceneContext->m_pScene;

    if (!s_Scene) {
        return false;
    }

    constexpr auto s_FactoryId = ResId<"[modules:/zhm5cripplebox.class].pc_entitytype">;

    TResourcePtr<ZTemplateEntityFactory> s_Factory;
    Globals::ResourceManager->LoadResource(s_Factory, s_FactoryId);

    if (!s_Factory) {
        Logger::Debug("[ModMenu] Resource is not loaded.");
        return false;
    }

    SExternalReferences s_ExternalRefs;

    Functions::ZEntityManager_NewEntity->Call(
        Globals::EntityManager,
        p_Entity,
        "",
        s_Factory,
        s_Scene.m_entityRef,
        s_ExternalRefs,
        -1
    );

    return static_cast<bool>(p_Entity);
}

void ModMenu::DeleteCrippleBox(ZEntityRef& p_Entity) {
    if (p_Entity) {
        Functions::ZEntityManager_DeleteEntity->Call(Globals::EntityManager, p_Entity, {});
        p_Entity = {};
    }
}

void ModMenu::SetInfiniteAmmo(const bool p_Enabled) {
    if (!p_Enabled) {
        DeleteCrippleBox(m_AmmoBox);
        m_IsInfiniteAmmoEnabled = false;
        return;
    }

    auto s_LocalHitman = SDK()->GetLocalPlayer();

    if (!s_LocalHitman || (!m_AmmoBox && !CreateCrippleBox(m_AmmoBox))) {
        return;
    }

    ZHM5CrippleBox* s_Box = m_AmmoBox.QueryInterface<ZHM5CrippleBox>();

    s_Box->m_bActivateOnStart = true;
    s_Box->m_rHitmanCharacter = s_LocalHitman;
    s_Box->m_bLimitedAmmo = false;
    s_Box->Activate(0);

    m_IsInfiniteAmmoEnabled = true;
}

void ModMenu::SetNoclip(const bool p_Enabled) {
    auto s_LocalHitman = SDK()->GetLocalPlayer();

    if (!s_LocalHitman) {
        return;
    }

    const auto s_Spatial = s_LocalHitman.m_entityRef.QueryInterface<ZSpatialEntity>();

    if (!s_Spatial) {
        return;
    }

    if (!m_NoclipBox) {
        if (!p_Enabled || !CreateCrippleBox(m_NoclipBox)) {
            return;
        }

        ZHM5CrippleBox* s_Box = m_NoclipBox.QueryInterface<ZHM5CrippleBox>();

        s_Box->m_bActivateOnStart = true;
        s_Box->m_rHitmanCharacter = s_LocalHitman;
        s_Box->m_bMovementAllowed = false;
        s_Box->Activate(0);
    }
    else {
        ZHM5CrippleBox* s_Box = m_NoclipBox.QueryInterface<ZHM5CrippleBox>();

        s_Box->m_bMovementAllowed = !p_Enabled;

        Functions::ZHM5CrippleBox_UpdateFlags->Call(s_Box);
        Functions::ZHM5CrippleBox_SetDataOnHitman->Call(s_Box->m_rHitmanCharacter, false);
    }

    if (p_Enabled) {
        m_NoclipPosition = s_Spatial->GetObjectToWorldMatrix();
    }

    m_IsNoclipEnabled = p_Enabled;
}

DEFINE_PLUGIN_DETOUR(ModMenu, void, OnClearScene, ZEntitySceneContext* th, bool p_FullyUnloadScene) {
    DeleteCrippleBox(m_AmmoBox);
    DeleteCrippleBox(m_NoclipBox);

    m_IsInfiniteAmmoEnabled = false;
    m_IsNoclipEnabled = false;
    m_HasSavedPosition = false;

    return { HookAction::Continue() };
}

DEFINE_PLUGIN_DETOUR(
    ModMenu,
    void,
    ZSecuritySystemCameraManager_OnFrameUpdate,
    ZSecuritySystemCameraManager* th,
    const SGameUpdateEvent& updateEvent
) {
    auto s_LocalHitman = SDK()->GetLocalPlayer();

    if (s_LocalHitman && s_LocalHitman.m_pInterfaceRef->m_bIsHiding) {
        return { HookAction::Return() };
    }

    return { HookAction::Continue() };
}

DEFINE_PLUGIN_DETOUR(
    ModMenu,
    void,
    ZSecuritySystemCamera_FrameUpdate,
    ZSecuritySystemCamera* th,
    const SGameUpdateEvent& updateEvent
) {
    auto s_LocalHitman = SDK()->GetLocalPlayer();

    if (s_LocalHitman && s_LocalHitman.m_pInterfaceRef->m_bIsHiding) {
        return { HookAction::Return() };
    }

    return { HookAction::Continue() };
}

DEFINE_PLUGIN_DETOUR(ModMenu, void, ZHM5ItemWeapon_SetBulletsInMagazine, IFirearm* th, int32_t nBullets) {
    if (!m_IsNoReloadEnabled) {
        return { HookAction::Continue() };
    }

    const auto s_LocalHitman = SDK()->GetLocalPlayer();

    if (!s_LocalHitman) {
        return { HookAction::Continue() };
    }

    ZHM5ItemWeapon* s_HM5ItemWeapon = static_cast<ZHM5ItemWeapon*>(th);

    if (s_HM5ItemWeapon->m_pOwner != s_LocalHitman.m_entityRef) {
        return { HookAction::Continue() };
    }

    if (s_HM5ItemWeapon->m_nBulletsFired == s_HM5ItemWeapon->m_nBulletsToFire) {
        s_HM5ItemWeapon->m_nBulletsFired = 0;
    }

    if (nBullets != 0) {
        return { HookAction::Continue() };
    }

    if (!s_LocalHitman.m_pInterfaceRef->IsInfiniteAmmoEnabled()) {
        auto s_Character = s_LocalHitman.m_pInterfaceRef->m_pCharacter.m_pInterfaceRef;
        auto s_Controllers = &s_Character->m_rSubcontrollerContainer.m_pInterfaceRef->m_aReferencedControllers;
        auto s_Inventory = static_cast<ZCharacterSubcontrollerInventory*>((*s_Controllers)[6].m_pInterfaceRef);

        const eAmmoType s_AmmoType = th->GetAmmoType();

        uint32 s_AmmoInPocket = Functions::ZCharacterSubcontrollerInventory_GetAmmoInPocketForType->Call(
            s_Inventory,
            s_AmmoType
        );

        if (s_AmmoInPocket > 0) {
            s_AmmoInPocket -= s_HM5ItemWeapon->GetMagazineCapacity();

            s_Inventory->m_nAmmoInPocket[static_cast<size_t>(s_AmmoType)] = s_AmmoInPocket;

            nBullets = s_HM5ItemWeapon->GetMagazineCapacity();
        }
    }
    else {
        nBullets = s_HM5ItemWeapon->GetMagazineCapacity();
    }

    p_Hook->CallOriginal(th, nBullets);

    return { HookAction::Return() };
}

DEFINE_PLUGIN_DETOUR(
    ModMenu,
    void,
    ZHitmanMorphemePostProcessor_UpdateWeaponRecoil,
    ZHitmanMorphemePostProcessor* th,
    float fDeltaTime,
    const THashMap<int32_t, int32_t, TDefaultHashMapPolicy<int32_t>>& charboneMap,
    TArrayRef<int32_t> hierarchy
) {
    if (m_IsNoRecoilEnabled) {
        return { HookAction::Return() };
    }

    return { HookAction::Continue() };
}

DEFINE_PLUGIN_DETOUR(
    ModMenu,
    void,
    ZHM5WeaponRecoilController_RecoilWeapon,
    ZHM5WeaponRecoilController* th,
    const TEntityRef<ZHM5ItemWeapon>& rWeapon
) {
    if (!m_IsNoRecoilEnabled) {
        return { HookAction::Continue() };
    }

    p_Hook->CallOriginal(th, rWeapon);

    th->m_vRecoil = SVector2(0.f, 0.f);

    return { HookAction::Return() };
}

DEFINE_PLUGIN_DETOUR(ModMenu, bool, ZHM5ItemWeapon_FireProjectiles, ZHM5ItemWeapon* th, bool bMayStartSound) {
    if (!m_IsSuperAccuracyEnabled) {
        return { HookAction::Continue() };
    }

    const auto s_LocalHitman = SDK()->GetLocalPlayer();

    if (!s_LocalHitman) {
        return { HookAction::Continue() };
    }

    if (th->m_pOwner != s_LocalHitman.m_entityRef) {
        return { HookAction::Continue() };
    }

    bool s_Result = p_Hook->CallOriginal(th, bMayStartSound);

    th->m_fPrecisionFactor = 0.f;

    return { HookAction::Return(), s_Result };
}

DEFINE_PLUGIN_DETOUR(ModMenu, bool, ZHM5ItemWeapon_IsFiring, IFirearm* th) {
    if (!m_IsRapidFireEnabled) {
        return { HookAction::Continue() };
    }

    const auto s_LocalHitman = SDK()->GetLocalPlayer();

    if (!s_LocalHitman) {
        return { HookAction::Continue() };
    }

    ZHM5ItemWeapon* s_HM5ItemWeapon = static_cast<ZHM5ItemWeapon*>(th);

    if (s_HM5ItemWeapon->m_pOwner != s_LocalHitman.m_entityRef) {
        return { HookAction::Continue() };
    }

    s_HM5ItemWeapon->m_tLastShootTime = ZGameTime {};

    return { HookAction::Continue() };
}

DEFINE_PLUGIN_DETOUR(ModMenu, bool, ZActor_YouGotHit, IBaseCharacter* th, const SHitInfo& hitInfo) {
    if (m_IsOneHitKillEnabled) {
        ZActor* s_Actor = static_cast<ZActor*>(th);

        s_Actor->m_fCurrentHitPoints = 0.f;
    }

    return { HookAction::Continue() };
}

DEFINE_ZHM_PLUGIN(ModMenu);

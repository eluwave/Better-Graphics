#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <Windows.h>
#include <thread>
#include "mount.hpp"
extern "C" IMAGE_DOS_HEADER __ImageBase;

#include <chrono>
#include <cstddef>
#include <exception>

#include <DynamicOutput/DynamicOutput.hpp>
#include <Mod/CppUserModBase.hpp>
#include <UE4SSRuntime.hpp>
#include <Unreal/CoreUObject/UObject/UnrealType.hpp>
#include <Unreal/Hooks/Hooks.hpp>
#include <Unreal/UObjectGlobals.hpp>
#include <Unreal/UnrealVersion.hpp>

#include <Unreal/UEngine.hpp>
#include <Unreal/World.hpp>
#include <Unreal/AActor.hpp>
#include <Unreal/UAssetRegistryHelpers.hpp>

namespace
{
    using namespace RC;
    using namespace RC::Unreal;
    using Clock = std::chrono::steady_clock;

    constexpr auto AssetPath =
        STR("/Game/Product/Asset/MeshVisualCustomize/MeshVisualCustomizeData.MeshVisualCustomizeData");
    constexpr auto ClassPath = STR("/Script/VOS_Product.VGMeshVisualCustomizeDataAsset");
    constexpr auto PaletteTag = STR("HairBase00");
    constexpr auto Parameter = STR("BrightModulationColor");

    template <typename T>
    bool validArray(const T& array)
    {
        return array.Num() >= 0 && array.Num() <= array.Max() && (!array.Num() || array.GetData());
    }

    // Visit only the loaded asset and use its reflected layout. A .pak mod
    // can change the number or order of palettes without affecting this lookup.
    bool patchWhenLoaded()
    {
        auto* asset = UObjectGlobals::StaticFindObject<UObject*>(nullptr, nullptr, AssetPath);
        const auto notReady = static_cast<EObjectFlags>(RF_NeedLoad | RF_NeedPostLoad |
            RF_NeedPostLoadSubobjects | RF_BeginDestroyed | RF_FinishDestroyed);
        if (!asset || asset->HasAnyFlags(notReady) || asset->HasAnyInternalFlags(EInternalObjectFlags::AsyncLoading))
            return false;

        auto* type = asset->GetClassPrivate();
        if (!type || type->GetPathName() != ClassPath)
        {
            Output::send<LogLevel::Warning>(STR("[Better Graphics] Unexpected asset class; no changes made.\n"));
            return true;
        }

        auto* palettes = CastField<FArrayProperty>(type->FindProperty(FName(STR("color_palettes"), FNAME_Find)));
        auto* entry = palettes ? CastField<FStructProperty>(palettes->GetInner()) : nullptr;
        auto* layout = entry ? entry->GetStruct().Get() : nullptr;
        auto* tag = layout ? CastField<FNameProperty>(layout->FindProperty(FName(STR("tag"), FNAME_Find))) : nullptr;
        auto* names = layout ? CastField<FArrayProperty>(layout->FindProperty(FName(STR("parameter_names"), FNAME_Find))) : nullptr;
        auto* nameEntry = names ? CastField<FNameProperty>(names->GetInner()) : nullptr;
        if (!tag || !nameEntry || tag->GetElementSize() != sizeof(FName) ||
            nameEntry->GetElementSize() != sizeof(FName) || entry->GetElementSize() <= 0 ||
            palettes->GetArrayDim() != 1 || names->GetArrayDim() != 1 || tag->GetArrayDim() != 1)
        {
            Output::send<LogLevel::Warning>(STR("[Better Graphics] Unexpected palette layout; no changes made.\n"));
            return true;
        }

        auto& rows = *palettes->ContainerPtrToValuePtr<FScriptArray>(asset);
        if (!validArray(rows))
        {
            Output::send<LogLevel::Warning>(STR("[Better Graphics] Invalid palette array; no changes made.\n"));
            return true;
        }
        const FName wantedTag(PaletteTag, FNAME_Find);
        const FName wantedName(Parameter, FNAME_Find);
        // UE 4.17 uses a heap-backed FScriptArray and does not have the
        // ArrayFlags field that UE4SS's modern FScriptArrayHelper reads.
        auto* data = static_cast<std::byte*>(rows.GetData());
        const auto stride = static_cast<std::size_t>(entry->GetElementSize());
        TArray<FName>* target = nullptr;
        for (int i = 0; !wantedTag.IsNone() && i < rows.Num(); ++i)
        {
            auto* row = static_cast<void*>(data + i * stride);
            if (*tag->ContainerPtrToValuePtr<FName>(row) != wantedTag)
                continue;
            if (target)
            {
                Output::send<LogLevel::Warning>(STR("[Better Graphics] Multiple HairBase00 palettes; no changes made.\n"));
                return true;
            }
            target = names->ContainerPtrToValuePtr<TArray<FName>>(row);
        }
        if (!target || !validArray(*target))
        {
            Output::send<LogLevel::Warning>(STR("[Better Graphics] HairBase00 palette missing or invalid; no changes made.\n"));
            return true;
        }

        const auto index = wantedName.IsNone() ? INDEX_NONE : target->Find(wantedName);
        if (index == INDEX_NONE)
            Output::send<LogLevel::Normal>(STR("[Better Graphics] HairBase00 has no BrightModulationColor entry; no changes needed.\n"));
        // Pattern values are keyed by position. If a replacement moved the
        // entry, removing it would reassign the remaining names to other values.
        else if (index != target->Num() - 1)
            Output::send<LogLevel::Warning>(STR("[Better Graphics] BrightModulationColor is not the final HairBase00 parameter; no changes made.\n"));
        else
        {
            const auto before = target->Num();
            target->RemoveAt(index, EAllowShrinking::No);
            Output::send<LogLevel::Normal>(
                STR("[Better Graphics] Removed BrightModulationColor from HairBase00 ({} -> {} parameter names; {} palettes).\n"),
                before, target->Num(), rows.Num());
        }
        return true;
    }

    class BetterGraphics final : public CppUserModBase
    {
    public:
        BetterGraphics()
        {
            ModName = STR("Better Graphics");
            ModVersion = STR("2.0.0");
            ModAuthors = STR("eluwave");
            ModDescription = STR("Better Graphics Blueprint and hair palette fix for Sword Art Online: Fatal Bullet.");
        }

        // Replacement materials must be visible before the game's first asset loads.
        // As in AdvancedCustomizationColors, never use reflection on this worker.
        void on_cpp_mods_loaded() override
        {
            if (startup.joinable()) return;
            startup = std::jthread([this](std::stop_token stop) {
                graphicsPak::StartupGate gate;
                const auto start = GetTickCount64();
                while (!stop.stop_requested() && GetTickCount64() - start < 30000)
                {
                    graphicsPak::ArchiveList list;
                    auto result = graphicsPak::probe(image, list);
                    if (result == Status::Incompatible) return;
                    if (gate.ready(list, GetTickCount64()))
                    {
                        mount(&list);
                        if (status != Status::Waiting) return;
                    }
                    Sleep(15);
                }
            });
        }

        void on_unreal_init() override
        {
            startup = {}; // Join before accessing the mount state on the game thread.
            if (!Version::IsEqual(4, 17))
            {
                Output::send<LogLevel::Warning>(STR("[Better Graphics] Expected Unreal Engine 4.17; no changes made.\n"));
                return;
            }
            if (!UE4SSRuntime::IsEngineTickAvailable())
            {
                Output::send<LogLevel::Warning>(STR("[Better Graphics] EngineTick unavailable; no changes made.\n"));
                return;
            }
            graphics = Hook::RegisterEngineTickPreCallback(
                [this](Hook::TCallbackIterationData<void>& info, UEngine* engine, float, bool) {
                    const auto now = Clock::now();
                    if (now < nextGraphics) return;
                    nextGraphics = now + std::chrono::milliseconds(250);
                    try
                    {
                        if (status == Status::Waiting) mount(nullptr);
                        if (status == Status::Waiting) return;
                        if (status != Status::Mounted)
                        {
                            const auto reason = status == Status::Legacy ? L"Legacy LogicMods PAK found. Leaving it to BPModLoader." :
                                status == Status::Missing ? L"Missing or empty BPBetterGraphics_5_P.pak or .sig." :
                                status == Status::Incompatible ? L"Unsupported game executable or platform." :
                                L"PAK mount rejected.";
                            Output::send<LogLevel::Warning>(STR("[Better Graphics] {}\n"), reason);
                            info.RemoveSelf();
                            return;
                        }
                        if (!reported)
                        {
                            Output::send<LogLevel::Normal>(STR("[Better Graphics] Mounted BPBetterGraphics_5_P.pak.\n"));
                            reported = true;
                        }
                        ensureActor(engine);
                    }
                    catch (const std::exception& e)
                    {
                        Output::send<LogLevel::Warning>(STR("[Better Graphics] Blueprint startup failed: {}\n"), to_wstring(e.what()));
                        info.RemoveSelf();
                    }
                }, {false, false, STR("BetterGraphics"), STR("LoadGraphics")});

            callback = Hook::RegisterEngineTickPreCallback(
                [this](Hook::TCallbackIterationData<void>& info, UEngine*, float, bool) {
                    using namespace std::chrono_literals;
                    const auto now = Clock::now();
                    if (now < nextAttempt)
                        return;
                    nextAttempt = now + 250ms;
                    try
                    {
                        if (patchWhenLoaded())
                            info.RemoveSelf();
                    }
                    catch (const std::exception& e)
                    {
                        Output::send<LogLevel::Warning>(STR("[Better Graphics] Palette patch failed: {}\n"), to_wstring(e.what()));
                        info.RemoveSelf();
                    }
                },
                {false, false, STR("BetterGraphics"), STR("PatchHairPalette")});
        }

        ~BetterGraphics() override
        {
            if (graphics) Hook::UnregisterCallback(graphics);
            if (callback)
                Hook::UnregisterCallback(callback);
        }

    private:
        using Status = graphicsPak::Status;
        void mount(const graphicsPak::ArchiveList* expected) noexcept
        {
            try
            {
                std::wstring path(32768, L'\0');
                auto n = GetModuleFileNameW(reinterpret_cast<HMODULE>(&__ImageBase), path.data(), DWORD(path.size()));
                if (!n || n >= path.size()) { status = Status::Missing; return; }
                path.resize(n);
                status = graphicsPak::attempt(image, path, expected);
            }
            catch (...) { status = Status::Rejected; }
        }

        void ensureActor(UEngine* engine)
        {
            if (!engine) return;
            auto viewport = engine->GetValuePtrByPropertyNameInChain<UObject*>(STR("GameViewport"));
            if (!viewport || !*viewport) return;
            auto current = (*viewport)->GetValuePtrByPropertyNameInChain<UWorld*>(STR("World"));
            if (!current || !*current) return;
            auto world = *current;
            auto level = world->GetValuePtrByPropertyNameInChain<UObject*>(STR("PersistentLevel"));
            if (!level || !*level) return;

            constexpr auto path = STR("/Game/Mods/BPBetterGraphics_5_P/ModActor.ModActor_C");
            // Resolve by name instead of holding a UObject across garbage collection.
            if (!actorPath.empty())
            {
                auto actor = UObjectGlobals::StaticFindObject<UObject*>(nullptr, nullptr, actorPath.c_str());
                // Other Blueprint mods also use ModActor_C and may reuse this name on reload.
                if (actor && actor->GetOuterPrivate() == *level && actor->GetClassPrivate()->GetPathName() == path)
                    return;
                actorPath.clear();
            }
            FAssetData data;
            data.SetObjectPath(FName(path, FNAME_Add));
            auto object = UAssetRegistryHelpers::GetAsset(data);
            if (object && object->IsA(UClass::StaticClass()))
            {
                auto type = static_cast<UClass*>(object);
                if (type->IsChildOf(AActor::StaticClass()))
                {
                    std::vector<UObject*> existing;
                    UObjectGlobals::FindAllOf(STR("ModActor_C"), existing);
                    for (auto actor : existing)
                        if (actor->GetClassPrivate() == type && static_cast<AActor*>(actor)->GetWorld() == world)
                        {
                            actorPath = actor->GetPathName();
                            return;
                        }
                    if (auto actor = world->SpawnActor(type))
                    {
                        actorPath = actor->GetPathName();
                        Output::send<LogLevel::Normal>(STR("[Better Graphics] Spawned {}\n"), actorPath);
                        return;
                    }
                }
            }
            Output::send<LogLevel::Warning>(STR("[Better Graphics] Could not load or spawn {}. Retrying.\n"), path);
            nextGraphics = Clock::now() + std::chrono::seconds(5);
        }

        unsigned char* image = reinterpret_cast<unsigned char*>(GetModuleHandleW(nullptr));
        Status status = Status::Waiting;
        bool reported{};
        StringType actorPath;
        Clock::time_point nextGraphics{};
        Hook::GlobalCallbackId graphics{};
        std::jthread startup;
        Hook::GlobalCallbackId callback{};
        Clock::time_point nextAttempt{};
    };
}

extern "C" __declspec(dllexport) RC::CppUserModBase* start_mod()
{
    return new BetterGraphics;
}

extern "C" __declspec(dllexport) void uninstall_mod(RC::CppUserModBase* mod)
{
    delete mod;
}

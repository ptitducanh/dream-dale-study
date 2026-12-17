// Hearthvale: restore a valley village. Walk (WASD / arrows / gamepad stick / touch stick anywhere on screen) to
// gather wood, stone and wheat, sell at the market, pay building sites, feed stations, hire workers, fill orders and
// open the ruins. Content: assets/data/content.json (rules) and visuals.json (building parts); the scene is generated
// by tools/gen_world.py. Flags: --new (ignore the save), --frames=N, --hold-keys=..., --touch=..., --screenshot=...,
// --autoplay (a bot follows the guide through the quest chain, fixed 1/30 s steps), --debug-ui
#include <algorithm>
#include <array>
#include <filesystem>
#include <map>
#include <span>
#include <chrono>
#include <memory>
#include <string>
#include <string_view>
#include <vector>

#include "anim/animator_component.h"
#include "audio/audio_system.h"
#include "collision/character_controller_component.h"
#include "collision/collider_component.h"
#include "collision/collision_world.h"
#include "core/asset_paths.h"
#include "core/log.h"
#include "core/parse.h"
#include "autopilot.h"
#include "director.h"
#include "economy.h"
#include "gameplay/follow_camera_component.h"
#include "hud.h"
#include "input/input.h"
#include "platform/application.h"
#include "platform/audio_device.h"
#include "platform/user_data.h"
#include "render/render_device.h"
#include "save.h"
#include "scene/builtin_components.h"
#include "scene/camera_component.h"
#include "scene/scene_file.h"
#include "scene/scene_renderer.h"
#include "ui/debug_ui.h"
#include "vfx/null_vfx_backend.h"
#include "vfx/render/effekseer_backend.h"
#include "vfx/vfx_effect_table.h"
#include "vfx/vfx_emitter_component.h"
#include "world/world.h"
#include "world_components.h"

namespace {

constexpr float kAutosaveSeconds = 20.f;
constexpr float kAutoplayStep = 1.f / 30.f;
// A portrait screen sees far less ground across: pull the camera back so the village still reads.
constexpr float kPortraitCameraPullback = 2.4f;

double nowSeconds() {
    return std::chrono::duration<double>(std::chrono::system_clock::now().time_since_epoch()).count();
}

bool hasFlag(const bm::AppArgs& args, const char* flag) {
    return std::find(args.extra.begin(), args.extra.end(), flag) != args.extra.end();
}

// The text after "--name=" for the last such argument, or empty.
std::string_view flagValue(const bm::AppArgs& args, std::string_view prefix) {
    std::string_view out;
    for (const std::string& a : args.extra) {
        if (a.starts_with(prefix)) out = std::string_view(a).substr(prefix.size());
    }
    return out;
}

std::string readText(const std::string& rel) {
    std::vector<unsigned char> bytes;
    if (!bm::readAsset(rel, bytes)) return {};
    return std::string(bytes.begin(), bytes.end());
}

class HearthvaleApp final : public bm::Application {
public:
    void onConfigure(bm::WindowDesc& desc) override {
        desc.title = "Hearthvale";
        desc.width = 1280;
        desc.height = 720;
        // --window=1080x1920: e.g. a portrait phone, to check the mobile layout on PC.
        if (const std::string_view w = flagValue(args(), "--window="); !w.empty()) {
            const size_t x = w.find('x');
            float fw = 0, fh = 0;
            if (x != std::string_view::npos && bm::parseFloat(w.substr(0, x), fw) && bm::parseFloat(w.substr(x + 1), fh) &&
                fw >= 64 && fh >= 64) {
                desc.width = static_cast<uint32_t>(fw);
                desc.height = static_cast<uint32_t>(fh);
            } else {
                BM_LOG_WARN("hv: ignoring --window=%.*s (want WxH)", static_cast<int>(w.size()), w.data());
            }
        }
        // --dp=2.6: the HUD's dp scale, to match a phone's display density (default: the window's).
        if (const std::string_view d = flagValue(args(), "--dp="); !d.empty() && !(bm::parseFloat(d, m_dpOverride) && m_dpOverride > 0.f)) {
            BM_LOG_WARN("hv: ignoring --dp=%.*s", static_cast<int>(d.size()), d.data());
            m_dpOverride = 0.f;
        }
    }

    void onEvent(const bm::Event& e) override {
        // Mobile: the OS may kill a backgrounded app without a Quit, so save now; catch up when it comes back.
        if (e.type == bm::EventType::EnterBackground && m_econ) {
            save();
        } else if (e.type == bm::EventType::EnterForeground && m_econ) {
            catchUp();
            if (m_hud && !m_awayText.empty()) m_hud->showAway(m_awayText);
            m_awayText.clear();
        }
    }

    bool onInit() override {
        bm::RenderDeviceDesc rd;
        rd.backend = args().backend;
        rd.vsync = args().vsync;
        m_renderer = bm::RenderDevice::create(window().nativeHandle(), rd);
        if (!m_renderer) return false;

        m_effekseer = bm::EffekseerBackend::create(*m_renderer);
        m_backend = m_effekseer ? static_cast<bm::VfxBackend*>(m_effekseer.get()) : &m_nullBackend;
        m_vfx = std::make_unique<bm::VfxSystem>(*m_backend);
        if (!bm::loadEffectTable(bm::resolveAsset("effects/effects.json"), *m_vfx)) return false;
        m_audio = std::make_unique<bm::AudioSystem>(bm::openAudioOutput());
        if (!m_audio->loadTable(bm::resolveAsset("audio/sounds.json").string())) {
            BM_LOG_WARN("hv: no sounds (audio/sounds.json); running silent");
        }

        // Keys, arrows and the left gamepad stick from the defaults; touch: a floating stick anywhere on screen
        // (touches that start on a HUD button are blocked below, so they never move the player).
        bm::addDefaultBindings(input());
        input().bindTouchStick(input().find("Move"), bm::TouchStickDesc{bm::TouchRect{0.f, 0.f, 1.f, 1.f}, 0.12f, 0.15f});
        m_confirm = input().addButtonAction("Confirm");
        input().bindKey(m_confirm, bm::Key::E);
        input().bindKey(m_confirm, bm::Key::Enter);
        input().bindKey(m_confirm, bm::Key::Space);
        input().bindGamepadButton(m_confirm, bm::GamepadButton::South);

        if (!loadGame()) return false;

        m_world = std::make_unique<bm::World>();
        m_world->setFixedStepCallback([this](float dt) { m_collision.step(dt); });
        bm::registerBuiltinComponents(m_registry, *m_renderer);
        bm::registerGameplayComponents(m_registry);
        bm::registerCollisionComponents(m_registry, m_collision);
        bm::registerAnimatorComponent(m_registry);
        bm::registerVfxComponents(m_registry, *m_vfx);
        hv::registerHearthvaleComponents(m_registry, input());

        const std::string scenePath = args().scenePath.empty() ? "scenes/world.json" : args().scenePath;
        const bm::SceneLoadResult loaded = bm::loadSceneFromFile(bm::resolveAsset(scenePath), *m_world, m_registry);
        if (!loaded.ok) {
            BM_LOG_ERROR("hv: scene load failed: %s", loaded.error.c_str());
            return false;
        }
        m_sceneRenderer = std::make_unique<bm::SceneRenderer>(*m_renderer);
        if (loaded.light) m_sceneRenderer->setLight(bm::toDirectionalLight(*loaded.light));

        if (m_hasSavePos) {
            if (bm::GameObject* p = m_world->get(m_world->findObject("player"))) {
                m_world->transforms().setLocalPosition(p->transform(), {m_save.playerX, 0.f, m_save.playerZ});
            }
        }
        m_director = std::make_unique<hv::Director>(*m_world, m_registry, *m_vfx, m_audio.get(), *m_econ);
        if (!m_director->loadVisuals("data/visuals.json")) return false;
        m_director->start();
        // World matrices are computed by update: run one empty update so the director never reads positions of 0.
        m_world->update(0.f);
        m_world->endFrame();
        if (hasFlag(args(), "--autoplay")) m_autopilot = std::make_unique<hv::Autopilot>(*m_world, *m_director, *m_econ);

        m_ui = bm::DebugUi::create(window(), *m_renderer);
        if (!m_ui) return false;
        m_ui->attachTo(*this);
        m_hud = hv::Hud::create(*m_renderer);
        if (m_hud && !m_awayText.empty()) m_hud->showAway(m_awayText);
        BM_LOG_INFO("hv: started (quest %d, gold %d)", m_econ->state().quest, m_econ->count("gold"));
        return true;
    }

    void onUpdate(float frameDt) override {
        // --autoplay steps a fixed 1/30 s per frame: with --no-vsync the chain plays far faster than real time.
        const float dt = m_autopilot ? kAutoplayStep : frameDt;
        input().setKeyboardBlocked(m_ui->wantsKeyboard());
        input().setPointerBlocked(m_ui->wantsPointer() || (m_hud && m_hud->wantsPointer()));
        // The catch mini-game reels while a finger is down anywhere or Space/E/Enter is held.
        m_director->setReelHeld(input().isDown(m_confirm) || input().pointer().down);
        if (m_autopilot) m_autopilot->update(dt);
        fitCameraToScreen();
        m_director->update(dt);
        m_world->update(dt);
        m_vfx->update(*m_world, dt);
        if (m_effekseer) m_effekseer->update(dt);
        m_world->endFrame();
        const bm::Vec3 p = m_director->playerPos();
        m_audio->setListener(p, {1, 0, 0});
        m_audio->update(dt);
        m_autosave += dt;
        if (m_autosave >= kAutosaveSeconds) {
            m_autosave = 0.f;
            save();
        }
    }

    void onRender() override {
        const std::array<float, 4> clear = {0.55f, 0.72f, 0.9f, 1.0f};
        const bm::Extent px = window().pixelSize();
        if (!m_renderer->beginFrame(px, clear)) return;
        m_sceneRenderer->setShadowFocus(m_director->playerPos());
        m_sceneRenderer->render(*m_world, px, &perf());
        perf().setDraws(m_sceneRenderer->stats().drawn + m_sceneRenderer->stats().shadowDrawn);
        if (m_effekseer) m_effekseer->render();
        {
            bm::ScopedPerfTimer uiTimer(&perf(), bm::PerfStage::Ui);
            m_ui->beginFrame(*m_renderer);
            if (hasFlag(args(), "--debug-ui")) {
                m_ui->drawOverlay(m_renderer->caps(), deltaTime());
                bm::drawPerfPanel(perf(), m_sceneRenderer->stats());
            }
            m_ui->drawTouchControls(input(), args().touchOverlay);
            if (m_hud) {
                const bm::Mat4 vp = viewProj(px);
                m_hud->frame(*m_director, *m_econ, vp, static_cast<int>(px.width), static_cast<int>(px.height),
                             m_dpOverride > 0.f ? m_dpOverride : window().displayScale(), input().pointer(), m_ui->wantsPointer(), input().wasPressed(m_confirm),
                             deltaTime());
            }
            m_ui->render(*m_renderer);
        }
        if (isLastFrame() && !args().screenshotPath.empty()) m_renderer->requestScreenshot(args().screenshotPath);
        m_renderer->endFrame();
    }

    void onShutdown() override {
        if (m_econ) save();
        if (m_ui) m_ui->detachFrom(*this);
        m_ui.reset();
        m_hud.reset();
        m_autopilot.reset();
        m_director.reset();
        if (m_vfx) m_vfx->stopAll();
        m_world.reset();      // components use the collision world and vfx in onDestroy
        m_registry = {};
        m_sceneRenderer.reset();
        m_vfx.reset();
        m_effekseer.reset();
        m_audio.reset();
        m_renderer.reset();  // waits for the GPU and frees everything left in the deletion queue
        BM_LOG_INFO("hv: shutdown done");
    }

private:
    // Content first (the game cannot run without it), then the save unless --new; offline time runs the stations.
    bool loadGame() {
        std::string why;
        auto content = hv::parseContent(readText("data/content.json"), &why);
        if (!content) {
            BM_LOG_ERROR("hv: content invalid: %s", why.c_str());
            return false;
        }
        m_content = std::make_unique<hv::Content>(std::move(*content));
        m_savePath = bm::userDataDir("BrewMonster", "hearthvale") / "save.json";
        m_save.state = hv::Economy::newGame(*m_content);
        if (!hasFlag(args(), "--new")) {
            std::vector<unsigned char> bytes;
            if (bm::readAsset(m_savePath, bytes)) {
                if (auto loaded = hv::parseSave(std::string(bytes.begin(), bytes.end()), *m_content, &why)) {
                    m_save = std::move(*loaded);
                    m_hasSavePos = true;
                    BM_LOG_INFO("save: loaded %s", m_savePath.string().c_str());
                } else {
                    BM_LOG_WARN("save: ignored (%s), starting fresh", why.c_str());
                }
            }
        }
        m_econ = std::make_unique<hv::Economy>(*m_content, m_save.state);
        if (m_hasSavePos) catchUp();
        return true;
    }

    void fitCameraToScreen() {
        bm::GameObject* o = m_world->get(m_world->findObject("camera"));
        auto* follow = o ? o->getComponent<bm::FollowCameraComponent>() : nullptr;
        if (!follow) return;
        if (m_baseCameraDistance <= 0.f) {
            m_baseCameraDistance = follow->distance;
            m_baseCameraOffset = follow->targetOffset;
        }
        const bm::Extent px = window().pixelSize();
        follow->distance = m_baseCameraDistance * (px.width < px.height ? kPortraitCameraPullback : 1.f);
        // A newly opened area gets a short glance; the follow camera's easing makes it a pan.
        const bm::Vec3 look = m_director ? m_director->cameraOffset() : bm::Vec3{};
        follow->targetOffset = {m_baseCameraOffset.x + look.x, m_baseCameraOffset.y, m_baseCameraOffset.z + look.z};
    }

    // Runs the economy for the time the game was closed and describes what piled up.
    void catchUp() {
        const double away = hv::offlineSeconds(m_save.savedAt, nowSeconds(), m_content->offlineMaxSeconds);
        if (away < 30.0) return;
        std::map<std::string, int> before;
        for (const auto& [id, p] : m_econ->state().processors) before[id] = p.output;
        for (const auto& [id, w] : m_econ->state().workers) before[id] = w.stock;
        m_econ->advance(away);
        m_econ->takeEvents();
        std::string text = "Away for " + std::to_string(static_cast<int>(away / 60)) + " min.";
        for (const auto& [id, p] : m_econ->state().processors) {
            if (p.output > before[id]) text += "\n" + m_content->building(id)->name + ": " + std::to_string(p.output - before[id]) + " ready";
        }
        for (const auto& [id, w] : m_econ->state().workers) {
            if (w.stock > before[id]) text += "\n" + m_content->building(id)->name + ": +" + std::to_string(w.stock - before[id]) + " stacked";
        }
        m_awayText = text;
        BM_LOG_INFO("save: caught up %.0f s offline", away);
    }

    void save() {
        m_save.savedAt = nowSeconds();
        const bm::Vec3 p = m_director ? m_director->playerPos() : bm::Vec3{};
        m_save.playerX = p.x;
        m_save.playerZ = p.z;
        const hv::QuestDef* q = m_econ->currentQuest();
        m_save.questId = q ? q->id : "done";
        const std::string text = hv::serializeSave(m_save);
        std::error_code ec;
        std::filesystem::create_directories(m_savePath.parent_path(), ec);
        if (bm::writeFileAtomic(m_savePath, std::span(reinterpret_cast<const uint8_t*>(text.data()), text.size()))) {
            BM_LOG_INFO("save: written");
        } else {
            BM_LOG_ERROR("save: could not write %s", m_savePath.string().c_str());
        }
    }

    bm::Mat4 viewProj(bm::Extent px) {
        const bm::CameraComponent* camera = nullptr;
        if (bm::GameObject* o = m_world->get(m_world->findObject("camera"))) camera = o->getComponent<bm::CameraComponent>();
        if (!camera) return bm::Mat4::identity();
        return camera->view(*m_world) *
               camera->projection(bm::CameraComponent::aspectFrom(px.width, px.height), m_renderer->depthMinusOneToOne());
    }

    // Declaration order is teardown order in reverse: the World (declared after the systems it uses) dies first.
    bm::CollisionWorld m_collision;
    std::unique_ptr<bm::RenderDevice> m_renderer;
    std::unique_ptr<bm::EffekseerBackend> m_effekseer;
    bm::NullVfxBackend m_nullBackend;
    bm::VfxBackend* m_backend = nullptr;
    std::unique_ptr<bm::VfxSystem> m_vfx;
    std::unique_ptr<bm::AudioSystem> m_audio;
    std::unique_ptr<hv::Content> m_content;
    hv::SaveFile m_save;
    std::unique_ptr<hv::Economy> m_econ;
    std::filesystem::path m_savePath;
    bool m_hasSavePos = false;
    std::string m_awayText;
    float m_dpOverride = 0.f;  // --dp
    float m_baseCameraDistance = 0.f;  // the scene's FollowCamera distance (landscape)
    bm::Vec3 m_baseCameraOffset{};      // the scene's FollowCamera target offset
    bm::ComponentRegistry m_registry;
    std::unique_ptr<bm::World> m_world;
    std::unique_ptr<bm::SceneRenderer> m_sceneRenderer;
    std::unique_ptr<hv::Director> m_director;
    std::unique_ptr<hv::Autopilot> m_autopilot;  // --autoplay
    std::unique_ptr<bm::DebugUi> m_ui;
    std::unique_ptr<hv::Hud> m_hud;
    bm::ActionId m_confirm;
    float m_autosave = 0.f;
};

}  // namespace

BM_DEFINE_APPLICATION(HearthvaleApp)

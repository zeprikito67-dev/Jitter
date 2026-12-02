#include <Geode/Geode.hpp>
#include <Geode/modify/GJBaseGameLayer.hpp>
#include <Geode/modify/PlayLayer.hpp>
#include "InputBuffer.hpp"

using namespace geode::prelude;
using namespace jcb;

namespace {

Config readConfig() {
    auto mod = Mod::get();
    Config c;
    c.enabled = mod->getSettingValue<bool>("enabled");
    c.debug = mod->getSettingValue<bool>("debug-mode");

    auto bm = mod->getSettingValue<std::string>("buffer-mode");
    c.bufferMode = (bm == "Adaptive") ? BufferMode::Adaptive : BufferMode::Strict;

    auto pm = mod->getSettingValue<std::string>("processing-mode");
    c.processingMode = (pm == "Always Queued") ? ProcessingMode::AlwaysQueued : ProcessingMode::LowLatency;

    int64_t sz = mod->getSettingValue<int64_t>("max-buffer-size");
    if (sz < 2) sz = 2;
    if (sz > 64) sz = 64;
    c.maxSize = static_cast<size_t>(sz);
    return c;
}

struct BypassGuard {
    bool prev;
    BypassGuard() : prev(InputBuffer::get().bypass) { InputBuffer::get().bypass = true; }
    ~BypassGuard() { InputBuffer::get().bypass = prev; }
};

// Entrega um evento ao jogo pelo caminho original (o hook ve bypass=true e repassa).
void deliver(GJBaseGameLayer* layer, InputEvent const& ev, Config const& cfg, char const* why) {
    if (cfg.debug) {
        log::debug("[JCB] deliver ({}) {} btn={} p1={}", why, ev.down ? "PRESS" : "RELEASE", ev.button, ev.isPlayer1);
    }
    BypassGuard guard;
    layer->handleButton(ev.down, ev.button, ev.isPlayer1);
}

void pump(GJBaseGameLayer* layer, Config const& cfg, char const* why) {
    auto& buf = InputBuffer::get();
    while (buf.canDeliver(cfg)) {
        deliver(layer, buf.popForDelivery(), cfg, why);
    }
}

void flushAll(GJBaseGameLayer* layer, Config const& cfg) {
    for (auto const& ev : InputBuffer::get().takeAll()) deliver(layer, ev, cfg, "flush");
}

bool isActivePlayLayer(GJBaseGameLayer* layer) {
    auto pl = PlayLayer::get();
    return pl && static_cast<GJBaseGameLayer*>(pl) == layer;
}

} // namespace

class $modify(JCBGameLayer, GJBaseGameLayer) {
    void handleButton(bool down, int button, bool isPlayer1) {
        auto& buf = InputBuffer::get();
        auto self = static_cast<GJBaseGameLayer*>(this);

        // Entrega interna nossa: passa direto para o original.
        if (buf.bypass) {
            GJBaseGameLayer::handleButton(down, button, isPlayer1);
            return;
        }

        auto cfg = readConfig();
        // Desligado ou fora de uma fase (editor, menus): nao mexe em nada.
        if (!isActivePlayLayer(self)) {
            GJBaseGameLayer::handleButton(down, button, isPlayer1);
            return;
        }
        if (!cfg.enabled) {
            if (buf.size() > 0) flushAll(self, cfg); // nao deixar eventos presos ao desligar
            GJBaseGameLayer::handleButton(down, button, isPlayer1);
            return;
        }

        InputEvent ev{down, button, isPlayer1};
        bool accepted = buf.enqueue(ev, cfg);
        if (cfg.debug) {
            log::debug("[JCB] {} {} btn={} p1={} queue={}", accepted ? "queued" : "dropped-duplicate",
                       down ? "PRESS" : "RELEASE", button, isPlayer1, buf.size());
        }

        // Low Latency: se ainda ha "orcamento" neste step, entrega agora (sem atraso).
        if (cfg.processingMode == ProcessingMode::LowLatency) {
            pump(self, cfg, "immediate");
        }
    }

    void processCommands(float dt) {
        auto cfg = readConfig();
        auto self = static_cast<GJBaseGameLayer*>(this);
        if (cfg.enabled && isActivePlayLayer(self)) {
            auto& buf = InputBuffer::get();
            buf.beginStep();
            pump(self, cfg, "step"); // eventos pendentes entram ANTES dos novos deste step
        }
        GJBaseGameLayer::processCommands(dt);
    }
};

class $modify(JCBPlayLayer, PlayLayer) {
    void resetLevel() {
        auto& buf = InputBuffer::get();
        buf.clearQueue();
        PlayLayer::resetLevel();

        // Solta tudo que entregamos como "pressionado" para nao ficar botao preso apos morrer/reiniciar.
        auto cfg = readConfig();
        for (auto const& ev : buf.takeHeldReleases()) {
            deliver(this, ev, cfg, "reset-release");
        }
        buf.resetAll();
    }

    void levelComplete() {
        PlayLayer::levelComplete();
        InputBuffer::get().resetAll();
    }

    void pauseGame(bool p0) {
        InputBuffer::get().resetAll(); // evita eventos fantasma ao despausar
        PlayLayer::pauseGame(p0);
    }

    void onQuit() {
        InputBuffer::get().resetAll(); // sem entregar nada: a layer esta sendo destruida
        PlayLayer::onQuit();
    }
};

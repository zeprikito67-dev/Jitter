#include "InputBuffer.hpp"

namespace jcb {

InputBuffer& InputBuffer::get() {
    static InputBuffer inst;
    return inst;
}

void InputBuffer::dropOldest() {
    // Preferencia: remover o par press->release mais antigo do mesmo botao
    // (efeito liquido nulo no estado), em vez de quebrar a alternancia.
    for (size_t i = 0; i + 1 < m_queue.size(); ++i) {
        auto const& a = m_queue[i];
        auto const& b = m_queue[i + 1];
        if (a.down && !b.down && key(a) == key(b)) {
            m_queue.erase(m_queue.begin() + i, m_queue.begin() + i + 2);
            return;
        }
    }
    if (!m_queue.empty()) m_queue.pop_front();
}

bool InputBuffer::enqueue(InputEvent const& ev, Config const& cfg) {
    int k = key(ev);
    auto it = m_lastQueued.find(k);
    if (it != m_lastQueued.end() && it->second == ev.down) return false; // duplicado/fantasma
    m_lastQueued[k] = ev.down;

    size_t cap = cfg.maxSize < 2 ? 2 : cfg.maxSize;
    while (m_queue.size() >= cap) dropOldest();
    m_queue.push_back(ev);
    return true;
}

size_t InputBuffer::budget(Config const& cfg) const {
    if (cfg.bufferMode == BufferMode::Adaptive && m_queue.size() > cfg.maxSize / 2) return 2;
    return 1;
}

bool InputBuffer::canDeliver(Config const& cfg) const {
    return !m_queue.empty() && m_deliveredThisStep < budget(cfg);
}

void InputBuffer::noteDelivered(InputEvent const& ev) {
    if (ev.down) m_delivered[key(ev)] = true;
    else m_delivered.erase(key(ev));
}

InputEvent InputBuffer::popForDelivery() {
    InputEvent ev = m_queue.front();
    m_queue.pop_front();
    ++m_deliveredThisStep;
    noteDelivered(ev);
    return ev;
}

std::vector<InputEvent> InputBuffer::takeAll() {
    std::vector<InputEvent> out(m_queue.begin(), m_queue.end());
    m_queue.clear();
    for (auto const& ev : out) noteDelivered(ev);
    return out;
}

std::vector<InputEvent> InputBuffer::takeHeldReleases() {
    std::vector<InputEvent> out;
    for (auto const& [k, held] : m_delivered) {
        if (!held) continue;
        InputEvent ev;
        ev.down = false;
        ev.button = k / 2;
        ev.isPlayer1 = (k % 2) == 1;
        out.push_back(ev);
    }
    m_delivered.clear();
    m_lastQueued.clear();
    return out;
}

void InputBuffer::beginStep() { m_deliveredThisStep = 0; }

void InputBuffer::clearQueue() {
    m_queue.clear();
    m_lastQueued = m_delivered; // alinha dedupe com o que o jogo realmente viu
}

void InputBuffer::resetAll() {
    m_queue.clear();
    m_lastQueued.clear();
    m_delivered.clear();
    m_deliveredThisStep = 0;
}

} // namespace jcb

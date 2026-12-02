#pragma once
#include <cstddef>
#include <cstdint>
#include <deque>
#include <unordered_map>
#include <vector>

namespace jcb {

enum class BufferMode { Strict, Adaptive };
enum class ProcessingMode { LowLatency, AlwaysQueued };

struct Config {
    bool enabled = true;
    BufferMode bufferMode = BufferMode::Strict;
    ProcessingMode processingMode = ProcessingMode::LowLatency;
    size_t maxSize = 16;
    bool debug = false;
};

struct InputEvent {
    bool down = false;
    int button = 1;
    bool isPlayer1 = true;
};

// Logica pura (sem Geode/GD): fila ordenada de eventos press/release.
class InputBuffer {
public:
    static InputBuffer& get();

    // false = descartado como duplicado (mesmo estado ja enfileirado para o botao).
    bool enqueue(InputEvent const& ev, Config const& cfg);

    bool canDeliver(Config const& cfg) const;
    InputEvent popForDelivery();               // marca como entregue neste step
    std::vector<InputEvent> takeAll();         // esvazia a fila em ordem (flush)
    std::vector<InputEvent> takeHeldReleases();// releases p/ botoes entregues como "down"

    void beginStep();
    void clearQueue();                         // limpa fila, preserva estado entregue
    void resetAll();                           // limpa tudo
    size_t size() const { return m_queue.size(); }

    bool bypass = false;                       // true enquanto entregamos ao jogo

private:
    static int key(InputEvent const& ev) { return ev.button * 2 + (ev.isPlayer1 ? 1 : 0); }
    size_t budget(Config const& cfg) const;
    void dropOldest();
    void noteDelivered(InputEvent const& ev);

    std::deque<InputEvent> m_queue;
    std::unordered_map<int, bool> m_lastQueued; // ultimo estado aceito na fila
    std::unordered_map<int, bool> m_delivered;  // estado ja entregue ao jogo (so "down")
    size_t m_deliveredThisStep = 0;
};

} // namespace jcb

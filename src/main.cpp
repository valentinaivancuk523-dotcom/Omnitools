#include <Geode/Geode.hpp>
#include <Geode/modify/PlayLayer.hpp>
#include <Geode/modify/GJGameLevel.hpp>
#include <Geode/modify/GJBaseGameLayer.hpp>
#include <Geode/modify/CCScheduler.hpp>
#include <Geode/modify/PauseLayer.hpp>
#include <Geode/modify/CCKeyboardDispatcher.hpp>
#include <filesystem>
#include <fstream>
#include <vector>
#include <string>

using namespace geode::prelude;

enum class MacroMode { Idle, Recording, Playing };

struct MacroInput {
    uint64_t frame = 0;
    bool push = false;
    int button = 1;
    bool player1 = true;
};

struct State {
    bool manualSafeMode = false;
    bool autoSafeMode = true;
    bool cheatActiveThisAttempt = false;

    bool noclipEnabled = false;
    bool showNoclipAccuracy = true;
    uint64_t totalFrames = 0;
    uint64_t noclipFrames = 0;
    uint32_t noclipDeaths = 0;
    bool diedThisFrame = false;

    bool speedhackEnabled = false;
    float speedhackValue = 1.0f;

    MacroMode macroMode = MacroMode::Idle;
    std::vector<MacroInput> inputs;
    uint64_t macroFrame = 0;
    size_t playIndex = 0;
    bool isInjecting = false;

    static State& get() {
        static State s;
        return s;
    }

    bool isCheatActive() const {
        if (noclipEnabled) return true;
        if (speedhackEnabled && std::abs(speedhackValue - 1.0f) > 0.001f) return true;
        if (macroMode == MacroMode::Playing) return true;
        return false;
    }

    bool isSafeModeActive() const {
        if (manualSafeMode) return true;
        if (autoSafeMode && (isCheatActive() || cheatActiveThisAttempt)) return true;
        return false;
    }

    void resetAttempt() {
        totalFrames = 0;
        noclipFrames = 0;
        noclipDeaths = 0;
        diedThisFrame = false;
        macroFrame = 0;
        playIndex = 0;
        if (macroMode == MacroMode::Recording) inputs.clear();
        cheatActiveThisAttempt = isCheatActive();
    }

    double noclipAccuracy() const {
        if (totalFrames == 0) return 100.0;
        double safe = static_cast<double>(totalFrames - std::min(noclipFrames, totalFrames));
        return (safe / static_cast<double>(totalFrames)) * 100.0;
    }

    bool saveMacro(const std::string& name = "macro.json") const {
        auto dir = Mod::get()->getSaveDir() / "macros";
        std::filesystem::create_directories(dir);
        matjson::Value root = matjson::Value::object();
        matjson::Value arr = matjson::Value::array();
        for (const auto& inp : inputs) {
            matjson::Value item = matjson::Value::object();
            item["f"] = static_cast<int64_t>(inp.frame);
            item["p"] = inp.push;
            item["b"] = static_cast<int64_t>(inp.button);
            item["p1"] = inp.player1;
            arr.push(item);
        }
        root["inputs"] = arr;
        std::ofstream out(dir / name);
        if (!out.is_open

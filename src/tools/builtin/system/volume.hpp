#pragma once

#include "platform/volume.hpp"
#include "tools/path_guard.hpp"   // arg_string
#include "tools/tool.hpp"

#include <algorithm>
#include <stdexcept>
#include <string>

class VolumeTool : public Tool {
public:
    std::string name() const override { return "volume"; }

    std::string description() const override {
        return "Lihat atau atur volume suara komputer. action: get, set, up, down, mute, "
               "unmute. value (0-100) wajib untuk set; untuk up/down bawaan 10.";
    }

    nlohmann::json parameters() const override {
        return {{"type", "object"},
                {"properties",
                 {{"action", {{"type", "string"},
                              {"enum", {"get", "set", "up", "down", "mute", "unmute"}}}},
                  {"value", {{"type", "integer"}, {"description", "Persen 0-100"}}}}},
                {"required", {"action"}}};
    }

    Risk risk(const nlohmann::json&) const override { return Risk::Safe; }

    std::string describe(const nlohmann::json& args) const override {
        try {
            return "Volume: " + arg_string(args, "action", "?");
        } catch (const std::exception&) {
            return "Volume (argumen tidak valid)";
        }
    }

    std::string execute(const nlohmann::json& args) override {
        const std::string action = arg_string(args, "action", "");
        const bool has_value = args.contains("value") && args["value"].is_number();
        const int value = has_value
                              ? static_cast<int>(std::clamp(args["value"].get<double>(), 0.0, 100.0))
                              : 10;

        if (action == "set") {
            if (!has_value) throw std::runtime_error("value wajib untuk action set.");
            volume::set_percent(value);
        } else if (action == "up" || action == "down") {
            const int now = volume::get().percent;
            volume::set_percent(std::clamp(now + (action == "up" ? value : -value), 0, 100));
        } else if (action == "mute" || action == "unmute") {
            volume::set_mute(action == "mute");
        } else if (action != "get") {
            throw std::runtime_error("action tidak dikenal: " + action);
        }

        const volume::State s = volume::get();
        return "Volume " + std::to_string(s.percent) + "%" + (s.muted ? " (dibisukan)" : "");
    }
};
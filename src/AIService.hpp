#pragma once

#include <Geode/Geode.hpp>
#include <Geode/utils/web.hpp>
#include <chrono>
#include <functional>
#include <string>

namespace infinity::ai {
    using Completion = std::function<void(bool, std::string const&)>;

    inline std::string jsonEscape(std::string const& input) {
        std::string out;
        out.reserve(input.size() + 16);
        for (unsigned char c : input) {
            switch (c) {
                case '"': out += "\\\""; break;
                case '\\': out += "\\\\"; break;
                case '\n': out += "\\n"; break;
                case '\r': out += "\\r"; break;
                case '\t': out += "\\t"; break;
                default: if (c < 0x20) out += ' '; else out += static_cast<char>(c);
            }
        }
        return out;
    }

    inline std::string designBrief(std::string const& prompt) {
        return
            "You are INFINITY's elite Geometry Dash level director: a world-class gameplay "
            "designer, rhythm mapper, art director, decorator, and difficulty verifier. "
            "Your job is to design an exceptional, coherent, buildable level plan, not a generic idea. "
            "Treat the user's requested difficulty as mandatory. If they request Extreme Demon, "
            "design for the Extreme Demon range: demanding but learnable patterns, deliberate "
            "skill tests, readable telegraphs, controlled choke points, varied transitions, "
            "consistent physics assumptions, and a fair difficulty curve. Do not make it hard "
            "by using random unreadable spam. If they request another difficulty, obey that instead. "
            "Create a strong original visual identity with a defined palette, foreground/midground/"
            "background layers, glow accents, pulses, particles, parallax suggestions, and deliberate "
            "negative space. Every gameplay section must have a musical purpose and a clear transition. "
            "Plan a memorable opening, escalation, signature set-piece, climax, and satisfying ending. "
            "Specify gameplay mode, speed, gravity, portals, orbs, pads, hazards, triggers, camera "
            "and decoration intent per section where appropriate. Give object placements as normalized "
            "coordinates or grid-relative values, with explicit durations and beat references. "
            "Avoid impossible collisions, blind jumps, contradictory geometry, and unsupported features. "
            "Before answering, internally critique the whole design for originality, rhythm, readability, "
            "difficulty consistency, visual density, performance, and feasibility; revise weak sections. "
            "Return ONLY valid JSON with keys: title, concept, difficulty, target_skill, bpm, song_sync, "
            "palette, visual_style, performance_budget, sections, validation, self_review. "
            "Each section must include name, duration_beats, gameplay_mode, speed, gameplay_events, "
            "decoration_layers, effects, transition, and difficulty_notes. Each event must include "
            "beat, x, y, type, and purpose. Include enough sections and specific events for a full level, "
            "not a short sample. Never claim the game level has already been created or saved. "
            "If the requested output exceeds your response budget, prioritize a complete structured "
            "blueprint over vague prose.\n\nUSER REQUEST:\n" + prompt;
    }

    inline void generatePlan(std::string const& prompt, Completion callback) {
        auto mod = geode::Mod::get();
        auto provider = mod->getSettingValue<std::string>("ai-provider");
        auto model = mod->getSettingValue<std::string>("ai-model");
        auto key = mod->getSettingValue<std::string>("ai-api-key");

        if (key.empty()) {
            callback(false, "Falta configurar la API key del proveedor elegido en Ajustes de GD Infinity.");
            return;
        }

        auto request = geode::web::WebRequest();
        request.timeout(std::chrono::seconds(120));
        request.header("Content-Type", "application/json");
        request.userAgent("GD-Infinity/0.3.0");

        auto brief = designBrief(prompt);
        std::string url;
        std::string body;

        if (provider == "claude") {
            url = "https://api.anthropic.com/v1/messages";
            request.header("x-api-key", key);
            request.header("anthropic-version", "2023-06-01");
            body = "{\"model\":\"" + jsonEscape(model) +
                "\",\"max_tokens\":12000,\"temperature\":0.7,"
                "\"system\":\"You are the premium level-design engine for GD Infinity. Follow the user's requested difficulty exactly. Output valid JSON only.\","
                "\"messages\":[{\"role\":\"user\",\"content\":\"" + jsonEscape(brief) + "\"}]}";
        } else if (provider == "gemini") {
            url = "https://generativelanguage.googleapis.com/v1beta/models/" +
                model + ":generateContent?key=" + key;
            body = "{\"contents\":[{\"role\":\"user\",\"parts\":[{\"text\":\"" +
                jsonEscape(brief) + "\"}]}],"
                "\"generationConfig\":{\"temperature\":0.7,\"maxOutputTokens\":12000,"
                "\"responseMimeType\":\"application/json\"}}";
        } else {
            auto base = mod->getSettingValue<std::string>("ai-base-url");
            while (!base.empty() && base.back() == '/') base.pop_back();
            if (base.rfind("https://", 0) != 0) {
                callback(false, "Por seguridad, la URL del proveedor debe comenzar con https://");
                return;
            }
            url = base + "/chat/completions";
            request.header("Authorization", "Bearer " + key);
            body = "{\"model\":\"" + jsonEscape(model) +
                "\",\"temperature\":0.7,\"max_tokens\":12000,\"messages\":["
                "{\"role\":\"system\",\"content\":\"Eres el motor premium de diseño de niveles GD Infinity. Devuelve exclusivamente JSON válido y respeta la dificultad solicitada.\"},"
                "{\"role\":\"user\",\"content\":\"" + jsonEscape(brief) + "\"}]}";
        }

        request.bodyString(body);
        geode::async::spawn(
            request.post(url),
            [callback = std::move(callback)](geode::web::WebResponse response) {
                if (!response.ok()) {
                    callback(false, "El proveedor de IA respondió HTTP " +
                        std::to_string(response.code()) +
                        ". Revisá el modelo, la API key, la cuota y el proveedor.");
                    return;
                }
                auto result = response.string().unwrapOr("");
                if (result.empty()) {
                    callback(false, "La IA devolvió una respuesta vacía.");
                    return;
                }
                // Keep the provider envelope intact until a dedicated, tested response parser is added.
                callback(true, result);
            }
        );
    }
}

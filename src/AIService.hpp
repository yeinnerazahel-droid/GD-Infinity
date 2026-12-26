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
                default:
                    if (c < 0x20) out += ' ';
                    else out += static_cast<char>(c);
            }
        }
        return out;
    }

    // Asynchronous request layer. The callback is dispatched by Geode's async runtime.
    // The result is the provider's raw JSON response; level parsing is a separate stage.
    inline void generatePlan(std::string const& prompt, Completion callback) {
        auto mod = geode::Mod::get();
        auto provider = mod->getSettingValue<std::string>("ai-provider");
        auto model = mod->getSettingValue<std::string>("ai-model");
        auto key = mod->getSettingValue<std::string>("ai-api-key");

        if (key.empty()) {
            callback(false, "Falta configurar tu API key en Ajustes de GD Infinity.");
            return;
        }

        std::string body;
        std::string url;
        auto request = geode::web::WebRequest();
        request.timeout(std::chrono::seconds(75));
        request.header("Content-Type", "application/json");
        request.userAgent("GD-Infinity/0.2.0");

        if (provider == "gemini") {
            url = "https://generativelanguage.googleapis.com/v1beta/models/" +
                model + ":generateContent?key=" + key;
            body = "{\"contents\":[{\"role\":\"user\",\"parts\":[{\"text\":"
                "\"Diseña un plan completo de nivel de Geometry Dash. Devuelve JSON válido "
                "con theme, difficulty, bpm, sections y objects. No afirmes que el nivel ya "
                "fue creado. Solicitud: " + jsonEscape(prompt) + "\"}]}],"
                "\"generationConfig\":{\"temperature\":0.85,\"responseMimeType\":\"application/json\"}}";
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
                "\",\"temperature\":0.85,\"messages\":[{\"role\":\"system\","
                "\"content\":\"Eres diseñador experto de niveles de Geometry Dash. "
                "Devuelve un plan JSON estructurado; no digas que ya se creó el nivel.\"},"
                "{\"role\":\"user\",\"content\":\"" + jsonEscape(prompt) + "\"}]}";
        }

        request.bodyString(body);
        geode::async::spawn(
            request.post(url),
            [callback = std::move(callback)](geode::web::WebResponse response) {
                if (!response.ok()) {
                    callback(false, "El proveedor de IA respondió con HTTP " +
                        std::to_string(response.code()) + ".");
                    return;
                }
                auto text = response.string().unwrapOr("La respuesta llegó vacía.");
                callback(true, text);
            }
        );
    }
}

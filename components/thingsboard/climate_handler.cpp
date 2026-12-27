#include "climate_handler.h"

#ifdef USE_CLIMATE

#include "esphome/components/climate/climate_mode.h"
#include "esphome/core/log.h"
#include <cmath>
#include <cstdlib>

namespace esphome {
namespace thingsboard {

static const char *TAG = "thingsboard.climate";

RpcResult ClimateHandler::handle_rpc(const std::string &method, const std::string &entity_id, JsonObject params, uint32_t device_id) {
  auto *obj = find_entity(App.get_climates(), entity_id, device_id);
  if (obj == nullptr) {
    ESP_LOGW(TAG, "Climate not found: %s", entity_id.c_str());
    return {ESP_ERR_NOT_FOUND, ""};
  }

  if (method == "control") {
    auto call = obj->make_call();
    if (!params["mode"].isUnbound())
      call.set_mode(params["mode"].as<std::string>());
    if (!params["target_temperature"].isUnbound())
      call.set_target_temperature(params["target_temperature"].as<float>());
    if (!params["target_temperature_low"].isUnbound())
      call.set_target_temperature_low(params["target_temperature_low"].as<float>());
    if (!params["target_temperature_high"].isUnbound())
      call.set_target_temperature_high(params["target_temperature_high"].as<float>());
    if (!params["target_humidity"].isUnbound())
      call.set_target_humidity(params["target_humidity"].as<float>());
    if (!params["fan_mode"].isUnbound())
      call.set_fan_mode(params["fan_mode"].as<std::string>());
    if (!params["swing_mode"].isUnbound())
      call.set_swing_mode(params["swing_mode"].as<std::string>());
    if (!params["preset"].isUnbound())
      call.set_preset(params["preset"].as<std::string>());
    call.perform();
  } else if (method == "set_mode") {
    if (params["mode"].isUnbound()) return {ESP_ERR_INVALID_ARG, ""};
    auto call = obj->make_call();
    call.set_mode(params["mode"].as<std::string>());
    call.perform();
  } else if (method == "set_temperature") {
    auto call = obj->make_call();
    if (!params["target_temperature"].isUnbound())
      call.set_target_temperature(params["target_temperature"].as<float>());
    if (!params["target_temperature_low"].isUnbound())
      call.set_target_temperature_low(params["target_temperature_low"].as<float>());
    if (!params["target_temperature_high"].isUnbound())
      call.set_target_temperature_high(params["target_temperature_high"].as<float>());
    call.perform();
  } else if (method == "set_fan_mode") {
    if (params["fan_mode"].isUnbound()) return {ESP_ERR_INVALID_ARG, ""};
    auto call = obj->make_call();
    call.set_fan_mode(params["fan_mode"].as<std::string>());
    call.perform();
  } else if (method == "set_swing_mode") {
    if (params["swing_mode"].isUnbound()) return {ESP_ERR_INVALID_ARG, ""};
    auto call = obj->make_call();
    call.set_swing_mode(params["swing_mode"].as<std::string>());
    call.perform();
  } else if (method == "set_preset") {
    if (params["preset"].isUnbound()) return {ESP_ERR_INVALID_ARG, ""};
    auto call = obj->make_call();
    call.set_preset(params["preset"].as<std::string>());
    call.perform();
  } else {
    ESP_LOGW(TAG, "Unknown climate method: %s", method.c_str());
    return {ESP_ERR_NOT_SUPPORTED, ""};
  }

  ESP_LOGD(TAG, "Climate %s: %s", entity_id.c_str(), method.c_str());
  return {ESP_OK, this->build_state_json(obj)};
}

void ClimateHandler::register_shared_attributes(register_fn reg) {
  for (auto *obj : App.get_climates()) {
    if (obj->is_internal()) continue;
    char buf[OBJECT_ID_MAX_LEN];
    reg(obj->get_object_id_to(buf), [obj](const std::string &value) {
      // Try parsing as JSON first for complex control
      bool parsed = json::parse_json(value, [obj](JsonObject root) -> bool {
        auto call = obj->make_call();
        if (!root["mode"].isUnbound())
          call.set_mode(root["mode"].as<std::string>());
        if (!root["target_temperature"].isUnbound())
          call.set_target_temperature(root["target_temperature"].as<float>());
        if (!root["fan_mode"].isUnbound())
          call.set_fan_mode(root["fan_mode"].as<std::string>());
        if (!root["preset"].isUnbound())
          call.set_preset(root["preset"].as<std::string>());
        call.perform();
        return true;
      });
      if (!parsed) {
        // Plain float value = set target temperature
        char *end = nullptr;
        float f = std::strtof(value.c_str(), &end);
        if (end == value.c_str() || !std::isfinite(f)) {
          ESP_LOGW(TAG, "Climate %s: ignoring non-numeric value '%s'",
                   LOG_STR_ARG(obj->get_log_name()), value.c_str());
          return;
        }
        auto call = obj->make_call();
        call.set_target_temperature(f);
        call.perform();
      }
    });
  }
}

size_t ClimateHandler::entity_count() const {
  return count_entities(App.get_climates());
}

void ClimateHandler::append_entity_ids(JsonArray arr) const {
  for (auto *obj : App.get_climates()) {
    if (obj->is_internal()) continue;
    char buf[OBJECT_ID_MAX_LEN];
    arr.add(obj->get_object_id_to(buf));
  }
}

void ClimateHandler::append_domain_info(JsonObject obj) const {
  size_t count = this->entity_count();
  if (count == 0) return;
  JsonObject domain = obj[this->domain()].to<JsonObject>();
  JsonArray methods = domain["methods"].to<JsonArray>();
  methods.add("control");
  methods.add("set_mode");
  methods.add("set_temperature");
  methods.add("set_fan_mode");
  methods.add("set_swing_mode");
  methods.add("set_preset");
  domain["count"] = count;
}

void ClimateHandler::append_entity_discovery(JsonArray arr) const {
  for (auto *obj : App.get_climates()) {
    if (obj->is_internal()) continue;
    JsonObject entity = arr.add<JsonObject>();
    char buf[OBJECT_ID_MAX_LEN];
    entity["id"] = obj->get_object_id_to(buf);
    char name[ENTITY_NAME_BUF_SIZE];
    entity["name"] = obj->get_name_to(name);
    JsonObject traits = entity["traits"].to<JsonObject>();

    auto climate_traits = obj->get_traits();

    // Supported modes
    JsonArray modes = traits["supported_modes"].to<JsonArray>();
    for (auto mode : climate_traits.get_supported_modes()) {
      modes.add(LOG_STR_ARG(climate::climate_mode_to_string(mode)));
    }

    // Two-point target temperature
    traits["supports_two_point"] = climate_traits.has_feature_flags(climate::CLIMATE_SUPPORTS_TWO_POINT_TARGET_TEMPERATURE);
    traits["supports_target_humidity"] = climate_traits.has_feature_flags(climate::CLIMATE_SUPPORTS_TARGET_HUMIDITY);

    // Visual temperature range
    traits["visual_min_temperature"] = climate_traits.get_visual_min_temperature();
    traits["visual_max_temperature"] = climate_traits.get_visual_max_temperature();
    traits["visual_temperature_step"] = climate_traits.get_visual_target_temperature_step();

    // Fan modes
    if (climate_traits.get_supports_fan_modes()) {
      JsonArray fan_modes = traits["supported_fan_modes"].to<JsonArray>();
      for (auto fm : climate_traits.get_supported_fan_modes()) {
        fan_modes.add(LOG_STR_ARG(climate::climate_fan_mode_to_string(fm)));
      }
      for (const auto *cfm : climate_traits.get_supported_custom_fan_modes()) {
        fan_modes.add(cfm);
      }
    }

    // Swing modes
    if (climate_traits.get_supports_swing_modes()) {
      JsonArray swing_modes = traits["supported_swing_modes"].to<JsonArray>();
      for (auto sm : climate_traits.get_supported_swing_modes()) {
        swing_modes.add(LOG_STR_ARG(climate::climate_swing_mode_to_string(sm)));
      }
    }

    // Presets
    if (climate_traits.get_supports_presets()) {
      JsonArray presets = traits["supported_presets"].to<JsonArray>();
      for (auto p : climate_traits.get_supported_presets()) {
        presets.add(LOG_STR_ARG(climate::climate_preset_to_string(p)));
      }
      for (const auto *cp : climate_traits.get_supported_custom_presets()) {
        presets.add(cp);
      }
    }
  }
}

void ClimateHandler::append_telemetry_fields(EntityBase *obj_base,
                                             const TelemetryEmit &emit) {
  auto *obj = static_cast<climate::Climate *>(obj_base);
  emit_field(emit, "mode",
             LOG_STR_ARG(climate::climate_mode_to_string(obj->mode)));
  emit_field(emit, "action",
             LOG_STR_ARG(climate::climate_action_to_string(obj->action)));
  emit_field(emit, "current_temperature", obj->current_temperature);
  emit_field(emit, "target_temperature", obj->target_temperature);
  emit_field(emit, "target_temperature_low", obj->target_temperature_low);
  emit_field(emit, "target_temperature_high", obj->target_temperature_high);
  if (obj->fan_mode.has_value()) {
    emit_field(emit, "fan_mode",
               LOG_STR_ARG(climate::climate_fan_mode_to_string(*obj->fan_mode)));
  }
  if (obj->has_custom_fan_mode()) {
    emit_field(emit, "custom_fan_mode", obj->get_custom_fan_mode());
  }
  emit_field(emit, "swing_mode",
             LOG_STR_ARG(climate::climate_swing_mode_to_string(obj->swing_mode)));
  if (obj->preset.has_value()) {
    emit_field(emit, "preset",
               LOG_STR_ARG(climate::climate_preset_to_string(*obj->preset)));
  }
  if (obj->has_custom_preset()) {
    emit_field(emit, "custom_preset", obj->get_custom_preset());
  }
  emit_field(emit, "current_humidity", obj->current_humidity);
  emit_field(emit, "target_humidity", obj->target_humidity);
}

std::string ClimateHandler::build_state_json(climate::Climate *obj) {
  // Re-use append_telemetry_fields so the RPC response and the time-series
  // push share the same shape. We splice each field's pre-encoded JSON literal
  // straight into the outgoing object via ArduinoJson's serialized() escape.
  return json::build_json([this, obj](JsonObject root) {
    this->append_telemetry_fields(
        obj, [&root](const std::string &k, const std::string &v) {
          root[k] = serialized(v);
        });
  });
}

}  // namespace thingsboard
}  // namespace esphome

#endif
